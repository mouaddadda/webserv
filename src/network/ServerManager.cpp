#include "ServerManager.hpp"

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
}

// cgi handler  is  in  the  handleCgiOutput function
void ServerManager::prepareResponse(Client &client)
{
  ServerConfig &serverCfg = listeningSockets[client.getServerListenFd()];
  ResponseBuilder::generateResponse(client, serverCfg,sessionManager);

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


void ServerManager::handleCgiOutput(int cgiFd)
{
  int clientFd = cgiToClient[cgiFd];
  Client &client = clients[clientFd];

  char buffer[PIPE_BUFFER_SIZE];
  ssize_t bytesRead = read(cgiFd, buffer, sizeof(buffer));

  if (bytesRead > 0)
  {
    client.getCgiBuffer().append(buffer, bytesRead);
    // client.updateLastActiveTime(); //this line makes  problem in the cgi we need to invistigate (mouad)  about it
  }
  else if (bytesRead == 0)
  {

    epoll_ctl(epollFd, EPOLL_CTL_DEL, cgiFd, NULL);

    close(cgiFd);
    
    cgiToClient.erase(cgiFd);

    int status = 0;
    waitpid(client.getCgiPid(), &status, 0);
    client.setCgiReadFd(-1);

    if ((WIFEXITED(status) && WEXITSTATUS(status) != 0) || WIFSIGNALED(status))
    {
      ResponseBuilder::buildErrorResponse(500, client.getResponse(), listeningSockets[client.getServerListenFd()]);
    }
    else
    {
      parseCgiResponse(client);
      client.getResponse().setStatusCode(200);
      client.getResponse().buildResponseBuffer();
    }

    struct epoll_event event;
    event.events = EPOLLOUT;
    event.data.fd = clientFd;
    epoll_ctl(epollFd, EPOLL_CTL_MOD, clientFd, &event);
  }
}



void ServerManager::run()
{
  struct epoll_event events[MAX_EVENTS];
  int readyCount;

  while (true)
  {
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

    //the logic of  the  time out  is need  to be in another  place  not in  here  but the first  run after  a  epool_wait

    for (std::map<int, int>::iterator it = cgiToClient.begin(); it != cgiToClient.end(); )
    {
      
      int cgiFd = it->first;
      int clientFd = it->second;

      std::map<int, Client>::iterator clientIt = clients.find(clientFd);
      
      if (clientIt == clients.end())
      {
         std::map<int, int>::iterator to_erase = it++;
         cgiToClient.erase(to_erase);
         continue;
      }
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

          std::map<int, int>::iterator to_erase = it++;
          cgiToClient.erase(to_erase);

          ResponseBuilder::buildErrorResponse(504, cgiClient.getResponse(), listeningSockets[cgiClient.getServerListenFd()]);

          cgiClient.setCgiPid(-1);
          cgiClient.setCgiReadFd(-1);
          cgiClient.setIsCgi(false);


          struct epoll_event event;
          event.events = EPOLLOUT;
          event.data.fd = clientFd;
          epoll_ctl(epollFd, EPOLL_CTL_MOD, clientFd, &event);
          continue;
        }
      }
      ++it;
    }
  }
};


