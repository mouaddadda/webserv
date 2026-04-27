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
}

void ServerManager::handleClientData(int fd)
{
  (void)fd;
}

void ServerManager::acceptNewConnection(int listeningFd)
{
  int clientFd = Socket::acceptNewClient(listeningFd);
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

  clients[clientFd] = Client(clientFd);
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
    if (readyCount == -1)
    {
      std::cout << "Failed to wait for epoll events\n";
      break;
    }

    for (int i = 0; i < readyCount; i++)
    {
      int activeFd = events[i].data.fd;

      if (isListeningSocket(activeFd))
        acceptNewConnection(activeFd);
      else if (events[i].events & EPOLLIN) // here  we  use  the  bit  was  operators to  know  the orrect  flag
        handleClientData(activeFd);
    }
  }
};
