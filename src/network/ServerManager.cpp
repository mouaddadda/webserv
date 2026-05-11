#include <cstdio>
#include "ServerManager.hpp"
#include "Defaults.hpp"
#include "Router.hpp"

ServerManager::ServerManager(const std::vector<ServerConfig> &configs)
{
  epollFd = epoll_create(1); // create the kernel fd that  pointes to a  structure that holds a tree where the  kernel  can trak  the  other  clients  Sockets
  if (epollFd == -1)
    throw std::runtime_error("Failed to create epoll instance");

  for (size_t i = 0; configs.size() > i; i++) // loop  for  every server  config  and  create  a  listening socket for it
  {

    std::vector<long> listenPorts = configs[i].getListen();


    for (size_t j = 0; j < listenPorts.size(); j++)
    {
      int port = static_cast<int>(listenPorts[j]);
      std::string host = configs[i].getServerNames()[0];
      int listenFd = Socket::setupListeningSocket(port, host);
      listeningSockets[listenFd] = configs[i]; // store  the  listning  sockets  so we can handel it  differntly then the client sockets
      struct epoll_event event;
      event.events = EPOLLIN;
      event.data.fd = listenFd;
      if (epoll_ctl(epollFd, EPOLL_CTL_ADD, listenFd, &event) == -1)
      {
        close(listenFd);
        throw std::runtime_error("Fatal: Failed to add listening socket to epoll");
      }

      std::cout << "Listening on http://" << host << ":" << port << " (FD: " << listenFd << ")" << std::endl;
    }
  }
}

ServerManager::~ServerManager()
{
  // TODO : on the end  close  the other fd ;
}

bool ServerManager::receiveNetworkData(int fd, Client &client)
{

  char buffer[BUFFER_SIZE];
  int readedBytes = recv(fd, buffer, BUFFER_SIZE, 0);

  if (readedBytes == 0)
  {
    std::cout << "Client on FD " << fd << " disconnected gracefully.\n";
    closeClientConnection(fd);
    return false;
  }
  else if (readedBytes < 0)
  {
    std::cerr << "Error : receiving network data from FD " << fd << std::endl;
    closeClientConnection(fd);
    return false;
  }

  client.updateLastActiveTime();

  std::vector<char> data(buffer, buffer + readedBytes);

  client.getParser().feed(data);

  return true;
}

void ServerManager::handleBody(Client &client)
{
  HttpRequest &request = client.getRequest();
  ServerConfig &serverCfg = listeningSockets[client.getServerListenFd()];

  Router router;
  router.resolveRoute(request, serverCfg, client);
  request.setRouteStatusCode(router.getStatusCode());
  request.setRoutedPath(router.getPhysicalPath());
  request.setRedirectUrl(router.getRedirectUrl());

  std::string method = request.getMethod();

  long maxBodySize = serverCfg.getClientMaxBodySize();
  request.setMaxBodySize(maxBodySize);

  if (maxBodySize > 0 && request.getTracker().getContentLength() > static_cast<size_t>(maxBodySize))
  {
    request.setState(ERROR_STATE);
    request.setHeader("Connection", "close");
    return request.setRouteStatusCode(413);
  }

  if (request.getRouteStatusCode() >= 300 && request.getRouteStatusCode() < 400)
    return request.setState(COMPLETE);

  if (request.getRouteStatusCode() < 400 && method == "POST")
    client.getParser().prepareBodyDestination(request, router.getrootPath());

  if (request.getRouteStatusCode() >= 400)
    request.setState(ERROR_STATE);
  else
    request.setState(BODY);
}

void ServerManager::prepareResponse(Client &client)
{
  ResponseBuilder::generateResponse(client, listeningSockets[client.getServerListenFd()]);

  struct epoll_event event;
  event.events = EPOLLOUT;
  event.data.fd = client.getFd();

  if (epoll_ctl(epollFd, EPOLL_CTL_MOD, client.getFd(), &event) == -1)
  {
    std::cerr << "Failed to switch FD " << client.getFd() << " to EPOLLOUT\n";
    closeClientConnection(client.getFd());
  }
}

void ServerManager::handleClientData(int fd)
{
  Client &currentClient = clients[fd];
  HttpRequest &request = currentClient.getRequest();

  if (!receiveNetworkData(fd, currentClient))
    return;

  currentClient.getParser().parse(request);

  if (request.getState() == HEADERS_DONE)
  {

    // debug  all headers in cpp98

    std::cout << "----------------------------Received Headers:\n";

    for (std::map<std::string, std::string>::const_iterator it = request.getHeaders().begin(); it != request.getHeaders().end(); ++it)
    {
      std::cout << "Header: " << it->first << " => " << it->second << std::endl;
    }

    std::cout << "------------------------------End header" << std::endl;

    handleBody(currentClient);
    if (request.getState() == BODY)
      currentClient.getParser().parse(request);
  }

  // debuf  all request  data  in here with cpp 98
  std::cout << "--- Request Data Debug ---" << std::endl;
  std::cout << "Method: " << request.getMethod() << std::endl;
  std::cout << "Path: " << request.getPath() << std::endl;
  std::cout << "Query: " << request.getQuery() << std::endl;
  std::cout << "Version: " << request.getVersion() << std::endl;
  std::cout << "Routed Path: " << request.getRoutedPath() << std::endl;
  std::cout << "Target File: " << request.getSavedFilePath() << std::endl;

  const std::vector<char> &body = request.getBody();
  std::cout << "Body Size: " << body.size() << " bytes" << std::endl;

  if (!body.empty())
  {
    std::cout << "Body Content: ";
    for (std::vector<char>::const_iterator it = body.begin(); it != body.end(); ++it)
    {
      std::cout << *it;
    }
    std::cout << std::endl;
  }

  std::cout << "-----------------------" << std::endl;

  if (request.getState() == COMPLETE || request.getState() == ERROR_STATE)
    prepareResponse(currentClient);
}

void ServerManager::resetClient(Client &client)
{
  client.getRequest() = HttpRequest();
  client.getResponse().clear();
  client.getParser() = HttpParser();
  client.setIsCgi(false);

  struct epoll_event event;
  event.events = EPOLLIN;
  event.data.fd = client.getFd();

  if (epoll_ctl(epollFd, EPOLL_CTL_MOD, client.getFd(), &event) == -1)
  {
    std::cerr << "Failed to switch FD " << client.getFd() << " back to EPOLLIN\n";
    closeClientConnection(client.getFd());
  }
}

void ServerManager::sendResponse(int fd)
{
  Client &client = clients[fd];
  HttpResponse &response = client.getResponse();

  if (response.getResponseBuffer().empty() && response.isFileStreamOpen())
  {
    char tempBuffer[SEND_BUFFER_SIZE];

    std::ifstream &stream = response.getFileStream();

    stream.read(tempBuffer, sizeof(tempBuffer));

    std::streamsize bytesRead = stream.gcount();

    if (bytesRead > 0)
    {
      response.appendToBuffer(tempBuffer, static_cast<size_t>(bytesRead));
    }

    if (stream.eof() || bytesRead == 0)
    {
      response.closeFileStream();
    }
  }

  const std::vector<char> &buffer = response.getResponseBuffer();

  if (!buffer.empty())
  {
    int sent = send(fd, buffer.data(), buffer.size(), 0);

    if (sent > 0)
    {
      response.eraseFromBuffer(sent);
      response.addBytesSent(sent);
      client.updateLastActiveTime();
    }
    else
    {
      std::cerr << "Client on FD " << fd << " disconnected or error during send.\n";
      closeClientConnection(fd);
      return;
    }
  }

  if (response.isComplete())
  {
    std::cout << "Successfully finished sending response to FD " << fd << "\n";

    bool keepAlive = true;
    std::map<std::string, std::string> headers = client.getRequest().getHeaders();

    if (client.getRequest().getVersion() == "HTTP/1.0")
      keepAlive = false;

    if (headers.count("Connection"))
    {
      if (headers["Connection"] == "close")
        keepAlive = false;
      else if (headers["Connection"] == "keep-alive")
        keepAlive = true;
    }

    if (keepAlive)
      resetClient(client);
    else
      closeClientConnection(fd);
  }
}

void ServerManager::acceptNewConnection(int listeningFd)
{
  int clientFd = -1;
  try
  {
    clientFd = Socket::acceptNewClient(listeningFd);
  }
  catch (const std::exception &e)
  {
    std::cerr << "Error accepting new client connection: " << e.what() << std::endl;
    return;
  }

  if (clientFd == -1)
  {
    std::cerr << "Failed to accept new client connection\n";
    return;
  }

  struct epoll_event event;
  event.events = EPOLLIN;
  event.data.fd = clientFd;
  if (epoll_ctl(epollFd, EPOLL_CTL_ADD, clientFd, &event) == -1)
  {
    close(clientFd);
    std::cerr << "Failed to add client socket to epoll\n";
    return;
  }

  clients[clientFd] = Client(clientFd, listeningFd); // store the client  in the  clients map so we can  track it and  handel it later when we get data from it
  std::cout << "Accepted new client connection (FD: " << clientFd << ")" << std::endl;
}

void ServerManager::closeClientConnection(int clientFd)
{
  epoll_ctl(epollFd, EPOLL_CTL_DEL, clientFd, NULL);
  close(clientFd);
  clients.erase(clientFd);
  std::cout << "Closed client connection (FD: " << clientFd << ")" << std::endl;
}

bool ServerManager::isListeningSocket(int fd) const
{
  return (listeningSockets.find(fd) != listeningSockets.end());
}

void ServerManager::run()
{
  struct epoll_event events[MAX_EVENTS];
  int readyCount;

  while (true)
  {

    readyCount = epoll_wait(epollFd, events, MAX_EVENTS, -1); // this is the epoll wait  for  any  action from any user then it  give you the list  of  all the active fds
    if (readyCount < 0)
      continue;

    for (int i = 0; i < readyCount; i++)
    {
      int activeFd = events[i].data.fd;

      // if (events[i].events & (EPOLLERR | EPOLLHUP)) //to  handel  when a  client close  its  connection without  sending  a  request or  when  there is  an error in the connection
      // {
      //   closeClientConnection(activeFd);
      //   continue;
      // }
      if (isListeningSocket(activeFd))
        acceptNewConnection(activeFd);
      else if (events[i].events & EPOLLIN) // here  we  use  the  bit  was  operators to  know  the correct  flag
        handleClientData(activeFd);
      else if (events[i].events & EPOLLOUT)
        sendResponse(activeFd);
    }
  }
};
