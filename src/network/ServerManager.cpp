#include "ServerManager.hpp"

ServerManager::ServerManager(const std::vector<ServerConfig> &configs)
{
  epollFd = epoll_create(1);
  if (epollFd == -1)
    throw std::runtime_error("Failed to create epoll instance");

  for (size_t i = 0; configs.size() > i; i++) // loop  for  every server  config  and  create  a  listening socket for it
  {
    std::vector<long> listenPorts = configs[i].getListen();

    for (size_t j = 0; j < listenPorts.size(); j++)
    {
      int port = static_cast<int>(listenPorts[j]);

      std::string host = configs[i].getHost();

      int listenFd = Socket::setupListeningSocket(port, host);

      listeningSockets[listenFd] = configs[i];

      struct epoll_event event;
      event.events = EPOLLIN;
      event.data.fd = listenFd;

      if (epoll_ctl(epollFd, EPOLL_CTL_ADD, listenFd, &event) == -1)
      {
        close(listenFd);
        throw std::runtime_error("Fatal: Failed to add listening socket to epoll");
      }

      std::cout << "Listening on http://" << host << ":" << port << std::endl;
    }
  }
}

ServerManager::~ServerManager()
{
}

void ServerManager::prepareResponse(Client &client)
{
  ServerConfig &serverCfg = listeningSockets[client.getServerListenFd()];

  ResponseBuilder::generateResponse(client, serverCfg, sessionManager);

  if (client.getIsCgi() && client.getCgiReadFd() != -1)
  {
    int cgiFd = client.getCgiReadFd();

    std::cout << "Prepared CGI response, now monitoring CGI FD " << cgiFd << " for output\n";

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

  if (!currentClient.readRequestData())
    return closeClientConnection(currentClient.getFd());

  currentClient.getParser().parse(request);

  if (request.getState() == HEADERS_DONE)
  {
    currentClient.processRequestData(listeningSockets[currentClient.getServerListenFd()]);
    if (request.getState() == BODY)
      currentClient.getParser().parse(request);
  }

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
  if (clients.find(clientFd) != clients.end())
  {
    Client &client = clients[clientFd];

    if (client.getIsCgi())
    {
      int cgiFd = client.getCgiReadFd();

      if (cgiFd != -1)
      {
        epoll_ctl(epollFd, EPOLL_CTL_DEL, cgiFd, NULL);
        cgiToClient.erase(cgiFd);
      }

      client.clearCgi();
    }
  }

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

void ServerManager::sendResponse(int fd)
{
  Client &client = clients[fd];
  HttpResponse &response = client.getResponse();
  HttpRequest &request = client.getRequest();

  if (!client.sendResponseData())
  {
    std::cerr << "[Network] Client on FD " << fd << " dropped connection during send.\n";
    closeClientConnection(fd);
    return;
  }

  if (response.isComplete())
  {
    std::cout << "[Network] Successfully finished sending response to FD " << fd << "\n";

    if (request.isKeepAlive())
      resetClient(client);
    else
      closeClientConnection(fd);
  }
}

// Parses the buffered CGI output, splits headers from body, and stores them in the client response.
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
    client.getResponse().setBody(rawOutput);
  }
}

// Reads CGI output from the pipe, appends it to the client's buffer,
// finalizes the CGI process when the pipe closes, and prepares the client response.
void ServerManager::handleCgiOutput(int cgiFd)
{
  int clientFd = cgiToClient[cgiFd];  // Find the client socket associated with this CGI pipe.
  Client &client = clients[clientFd]; // Get the client object so the CGI output can be stored in it.

  char buffer[PIPE_BUFFER_SIZE];
  ssize_t bytesRead = read(cgiFd, buffer, sizeof(buffer)); // Read available CGI output from the pipe.

  if (bytesRead > 0)
  {
    client.getCgiBuffer().append(buffer, bytesRead); // Append the new CGI bytes to the accumulated output.
  }
  else if (bytesRead == 0)
  {
    epoll_ctl(epollFd, EPOLL_CTL_DEL, cgiFd, NULL); // Remove the CGI pipe from epoll because the child finished writing.
    close(cgiFd);                                   // Close the read end of the CGI pipe; no more data will arrive.
    cgiToClient.erase(cgiFd);                       // Remove the CGI-to-client mapping because the pipe is done.

    int status = 0;
    waitpid(client.getCgiPid(), &status, 0); // Reap the CGI child to avoid a zombie process.
    client.setCgiReadFd(-1);                 // Mark the CGI read FD as invalid in the client state.

    if ((WIFEXITED(status) && WEXITSTATUS(status) != 0) || WIFSIGNALED(status))
    {
      ResponseBuilder::buildErrorResponse(500, client.getResponse(), listeningSockets[client.getServerListenFd()]);
    }
    else
    {
      parseCgiResponse(client);                   // Split CGI headers/body and copy them into the HTTP response.
      client.getResponse().setStatusCode(200);    // Set the final HTTP status to success.
      client.getResponse().buildResponseBuffer(); // Serialize the response into the send buffer.
    }

    struct epoll_event event;                            // Prepare an epoll event for sending the response to the client.
    event.events = EPOLLOUT;                             // Switch the client socket to writable mode.
    event.data.fd = clientFd;                            // Monitor the client socket itself, not the CGI pipe.
    epoll_ctl(epollFd, EPOLL_CTL_MOD, clientFd, &event); // Update epoll so the response can be sent.
  }
}

// Checks all connected clients for request, body, keep-alive, and CGI timeouts,
// then closes or converts timed-out requests into error responses.
void ServerManager::checkTimeouts()
{
  time_t currentTime = time(NULL);

  std::map<int, Client>::iterator it = clients.begin();

  while (it != clients.end())
  {
    Client &client = it->second;
    HttpRequest &request = client.getRequest();

    double idleTime = difftime(currentTime, client.getLastActiveTime());

    bool shouldDisconnect = false;

    if ((request.getState() == REQUEST_LINE || request.getState() == COMPLETE) && idleTime > KEEP_ALIVE_TIMEOUT)
    {
      shouldDisconnect = true;
    }
    else if (request.getState() == HEADERS && idleTime > HEADER_TIMEOUT)
    {
      std::cout << "[Timeout] Client " << client.getFd() << " header timeout." << std::endl;

      request.setRouteStatusCode(408);

      request.setState(ERROR_STATE);

      prepareResponse(client);

      client.updateLastActiveTime();
    }
    else if (request.getState() == BODY && idleTime > BODY_TIMEOUT)
    {
      std::cout << "[Timeout] Client " << client.getFd() << " body timeout." << std::endl;

      request.setRouteStatusCode(408);

      request.setState(ERROR_STATE);

      prepareResponse(client);

      client.updateLastActiveTime();
    }
    else if (client.getIsCgi() && idleTime > CGI_TIMEOUT_SECONDS)
    {
      std::cout << "[Timeout] Client " << client.getFd() << " CGI timeout. Sending 504." << std::endl;

      int cgiFd = client.getCgiReadFd();
      if (cgiFd != -1)
      {
        epoll_ctl(epollFd, EPOLL_CTL_DEL, cgiFd, NULL);
        cgiToClient.erase(cgiFd);
      }

      client.clearCgi();

      request.setRouteStatusCode(504);
      request.setState(ERROR_STATE);
      prepareResponse(client);

      client.updateLastActiveTime();
    }

    if (shouldDisconnect)
    {
      epoll_ctl(epollFd, EPOLL_CTL_DEL, client.getFd(), NULL);
      close(client.getFd());

      std::map<int, Client>::iterator to_erase = it;
      ++it;
      clients.erase(to_erase);
    }
    else
    {
      ++it;
    }
  }
}

void ServerManager::run()
{
  struct epoll_event events[MAX_EVENTS];
  int readyCount;

  while (true)
  {
    readyCount = epoll_wait(epollFd, events, MAX_EVENTS, 1000);
    if (readyCount < 0)
      continue;

    for (int i = 0; i < readyCount; i++)
    {
      // contains: a listening socket FD, a client socket FD, or a CGI pipe FD
      int activeFd = events[i].data.fd;

      if (isListeningSocket(activeFd))
        acceptNewConnection(activeFd);
      else if (isCgi_fd(activeFd))
        handleCgiOutput(activeFd);
      else if (events[i].events & EPOLLIN)
        handleClientData(activeFd);
      else if (events[i].events & EPOLLOUT)
        sendResponse(activeFd);
      else if (events[i].events & (EPOLLERR | EPOLLHUP)) // epoll error / hang up
        closeClientConnection(activeFd);
    }
    checkTimeouts();
  }
};
