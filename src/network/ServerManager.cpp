#include <cstdio>
#include "ServerManager.hpp"
#include "Defaults.hpp"
#include "Router.hpp"
#include "ResponseBuilder.hpp"

#include "StringUtils.hpp"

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
      struct epoll_event event;                // this  structure  is  used to  tell the kernel  what  events we want to  track for this fd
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

// cgi handler  is  in  the  handleCgiOutput function
void ServerManager::prepareResponse(Client &client)
{
  ServerConfig &serverCfg = listeningSockets[client.getServerListenFd()];
  ResponseBuilder::generateResponse(client, serverCfg);

  // If ResponseBuilder triggered a CGI script, hook it into Epoll
  if (client.getIsCgi() && client.getCgiReadFd() != -1)
  {
    int cgiFd = client.getCgiReadFd();

    std::cout << "Prepared CGI response, now monitoring CGI FD " << cgiFd << " for output\n";

    // Map the CGI pipe to this client
    // cgiToClient[cgiFd] = client.getFd();

    // Tell Epoll to watch the CGI pipe for Reading (EPOLLIN)
    struct epoll_event event;
    event.events = EPOLLIN;
    event.data.fd = cgiFd;
    if (epoll_ctl(epollFd, EPOLL_CTL_ADD, cgiFd, &event) == -1)
    {
      std::cerr << "Failed to add CGI FD to epoll\n";
      closeClientConnection(client.getFd());
    }
    cgiToClient[cgiFd] = client.getFd();
  }
  else
  {
    // Normal static file logic -> switch client to EPOLLOUT
    struct epoll_event event;
    event.events = EPOLLOUT;
    event.data.fd = client.getFd();
    if (epoll_ctl(epollFd, EPOLL_CTL_MOD, client.getFd(), &event) == -1)
    {
      std::cerr << "Failed to switch FD " << client.getFd() << " to EPOLLOUT\n";
      closeClientConnection(client.getFd());
    }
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
  client.getCgiBuffer().clear();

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

bool ServerManager::isCgi_fd(int fd) const
{
  return (cgiToClient.find(fd) != cgiToClient.end());
}

void ServerManager::run()
{
  struct epoll_event events[MAX_EVENTS];
  int readyCount;

  while (true)
  {
    // Change -1 to a small value (e.g., 1000 milliseconds) so the loop unblocks every 1 second, even if there is no network traffic.
    readyCount = epoll_wait(epollFd, events, MAX_EVENTS, 1000); // this is the epoll wait  for  any  action from any user then it  give you the list  of  all the active fds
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
      else if (isCgi_fd(activeFd))
        handleCgiOutput(activeFd);
      else if (events[i].events & EPOLLIN) // here  we  use  the  bit  was  operators to  know  the correct  flag
        handleClientData(activeFd);
      else if (events[i].events & EPOLLOUT)
        sendResponse(activeFd);
    }

    // 3. THIS IS THE BEST PLACE FOR TIMEOUT LOGIC
    for (std::map<int, int>::iterator it = cgiToClient.begin(); it != cgiToClient.end(); ++it)
    {
      int cgiFd = it->first;
      int clientFd = it->second;

      std::map<int, Client>::iterator clientIt = clients.find(clientFd);
      if (clientIt == clients.end())
         continue;
      Client &cgiClient = clientIt->second;

      if (cgiClient.getIsCgi())
      {
        time_t current_time = time(NULL);
        if (current_time - cgiClient.getLastActiveTime() > CGI_TIMEOUT_SECONDS)
        {
          std::cout << "CGI process for client FD " << clientFd << " timed out. Terminating CGI process.\n";
          pid_t cgiPid = cgiClient.getCgiPid();
           if (cgiPid > 0)
           {
             kill(cgiPid, SIGKILL);
             waitpid(cgiPid, NULL, 0);
           }
          epoll_ctl(epollFd, EPOLL_CTL_DEL, cgiFd, NULL);
          close(cgiFd);
          // cgiToClient.erase(cgiFd);

          ResponseBuilder::buildErrorResponse(504, cgiClient.getResponse(), listeningSockets[cgiClient.getServerListenFd()]);

          cgiClient.setCgiPid(-1);
          cgiClient.setCgiReadFd(-1);
          cgiClient.setIsCgi(false);
          // Switch cgiClient to EPOLLOUT to send the response
          struct epoll_event event;
          event.events = EPOLLOUT;
          event.data.fd = clientFd;
          epoll_ctl(epollFd, EPOLL_CTL_MOD, clientFd, &event);
        }
      }
    }
  }
};

void parseCgiResponse(Client &client)
{
  std::string rawOutput = client.getCgiBuffer();
  size_t headerEnd = rawOutput.find("\r\n\r\n");

  if (headerEnd != std::string::npos)
  {
    std::string headersPart = rawOutput.substr(0, headerEnd);
    std::string bodyPart = rawOutput.substr(headerEnd + 4);

    // Basic parsing of CGI headers
    size_t pos = 0;
    while (pos < headersPart.length())
    {
      size_t lineEnd = headersPart.find("\r\n", pos);
      if (lineEnd == std::string::npos)
        lineEnd = headersPart.length();
      
      std::string line = headersPart.substr(pos, lineEnd - pos);
      size_t colon = line.find(':');
      if (colon != std::string::npos)
      {
        std::string key = line.substr(0, colon);
        std::string val = line.substr(colon + 1);

        client.getResponse().setHeader(key, StringTrim(val));
      }
      pos = lineEnd + 2;
    }
    client.getResponse().setBody(bodyPart);
    std::cout << "Parsed CGI Headers and Body successfully.\n";
  }
  else
  {
    // Fallback if no headers were found
    client.getResponse().setBody(rawOutput);
  }
}

void ServerManager::handleCgiOutput(int cgiFd)
{
  int clientFd = cgiToClient[cgiFd];
  Client &client = clients[clientFd];

  char buffer[BUFFER_SIZE];
  ssize_t bytesRead = read(cgiFd, buffer, sizeof(buffer));

  if (bytesRead > 0)
  {
    client.getCgiBuffer().append(buffer, bytesRead);
    // Update last active time to prevent premature timeout
    client.updateLastActiveTime();
  }
  else if (bytesRead == 0)
  { // EOF REACHED: The script is finished!

    // 1. Remove the pipe from epoll, close it, and erase from map
    epoll_ctl(epollFd, EPOLL_CTL_DEL, cgiFd, NULL);
    close(cgiFd);
    cgiToClient.erase(cgiFd);

    // 2. Safely reap the child process
    int status = 0;
    waitpid(client.getCgiPid(), &status, 0);
    client.setCgiReadFd(-1);

 

    // 3. Prepare the final HTTP response
    // Check if the script encountered an error (e.g., Python Syntax Error)
    if ((WIFEXITED(status) && WEXITSTATUS(status) != 0) || WIFSIGNALED(status))
    {
      std::cerr << "CGI Script failed or crashed!\n";
      ResponseBuilder::buildErrorResponse(500, client.getResponse(), listeningSockets[client.getServerListenFd()]);
    }
    else
    {
      // Prepare the final HTTP response on Success
      parseCgiResponse(client);
      client.getResponse().setStatusCode(200);
      client.getResponse().buildResponseBuffer();
    }

    // 4. Tell Epoll the client is now ready to receive the response
    struct epoll_event event;
    event.events = EPOLLOUT;
    event.data.fd = clientFd;
    epoll_ctl(epollFd, EPOLL_CTL_MOD, clientFd, &event);
  }
  // If bytesRead < 0 (like EAGAIN), we just return and wait for the next epoll cycle
  // else
  // {
  //   // Hard pipe failure check
  //   if (errno != EAGAIN && errno != EWOULDBLOCK)
  //   {
  //     std::cerr << "Fatal pipe error reading CGI output.\n";
  //     epoll_ctl(epollFd, EPOLL_CTL_DEL, cgiFd, NULL);
  //     close(cgiFd);
  //     cgiToClient.erase(cgiFd);
      
  //     kill(client.getCgiPid(), SIGKILL);
  //     waitpid(client.getCgiPid(), NULL, 0);
  //     client.setCgiReadFd(-1);

  //     ResponseBuilder::buildErrorResponse(500, client.getResponse(), listeningSockets[client.getServerListenFd()]);
      
  //     struct epoll_event event;
  //     event.events = EPOLLOUT;
  //     event.data.fd = clientFd;
  //     epoll_ctl(epollFd, EPOLL_CTL_MOD, clientFd, &event);
  //   }
  // }
}
