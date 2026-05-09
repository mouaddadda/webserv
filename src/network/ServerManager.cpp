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
    int port = static_cast<int>(configs[i].getListen());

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

  std::string method = request.getMethod();
  if (request.getRouteStatusCode() < 400 && method == "POST")
    client.getParser().prepareBodyDestination(request, router.getrootPath());

  if (request.getRouteStatusCode() >= 400)
    request.setState(ERROR_STATE);
  else
    request.setState(BODY);
}

void ServerManager::prepareResponse(Client &client)
{
  HttpRequest &request = client.getRequest();

  if (request.getState() == ERROR_STATE)
  {
    // here we  get  back the nessesary  error  page
    std::cout << "Building Error Response for FD " << client.getFd() << "\n";
  }
  else if (client.getIsCgi())
  {
    // her do what  related  to the  cgi
    std::cout << "Preparing CGI Execution for FD " << client.getFd() << "\n";
  }
  else
  {
    // TODO: Build a standard static HTTP response (e.g., "HTTP/1.1 200 OK...")
    // to serve the requested HTML file, image, or directory listing.
    std::cout << "Building Static File Response for FD " << client.getFd() << "\n";
  }
  // TODO: Once the response string is built and saved in the Client object,
  // you MUST modify the epoll event for this FD to listen for EPOLLOUT instead of EPOLLIN!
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

  if (request.getState() == COMPLETE || request.getState() == ERROR_STATE)
    prepareResponse(currentClient);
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
    }
  }
};
