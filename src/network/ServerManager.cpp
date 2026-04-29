#include "ServerManager.hpp"
#include "Defaults.hpp"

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

void ServerManager::handleClientData(int fd)
{
  char buffer[BUFFER_SIZE];

  int readedBytes = recv(fd, buffer, BUFFER_SIZE, 0);

  if (readedBytes == 0)
  {
    std::cout << "Client on FD " << fd << " disconnected gracefully.\n";
    return closeClientConnection(fd);
  }
  else if (readedBytes < 0) // recv() returns -1 on a network error
  {
    std::cerr << "Error: Failed to read from FD " << fd << ".\n";
    return closeClientConnection(fd);
  }

  clients[fd].updateLastActiveTime();

  std::vector<char> data(buffer, buffer + readedBytes);

  clients[fd].getParser().parser(clients[fd].getRequest(), data);

  if (clients[fd].getRequest().getState() == COMPLETE)
  {
    std::cout << "--- Successfully parsed entire request for FD " << fd << " ---\n";
    std::cout << "Method: " << clients[fd].getRequest().getMethod() << "\n";
    std::cout << "Path: " << clients[fd].getRequest().getPath() << "\n";
    std::cout << "HTTP Version: " << clients[fd].getRequest().getVersion() << "\n";
    std::cout << "Headers:\n";

    for (std::map<std::string, std::string>::const_iterator it = clients[fd].getRequest().getHeaders().begin(); it != clients[fd].getRequest().getHeaders().end(); ++it)
    {
      std::cout << "  " << it->first << ": " << it->second << "\n";
    }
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
    }
  }
};
