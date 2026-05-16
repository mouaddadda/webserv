#pragma once

#include <vector>
#include <map>
#include <sys/epoll.h>
#include <iostream>
#include <unistd.h>
#include "Socket.hpp"
#include "Client.hpp"
#include "ServerConfig.hpp"
#include "ResponseBuilder.hpp"

#include "CgiHandler.hpp"

class ServerManager
{

private:
  int epollFd;
  std::map<int, ServerConfig> listeningSockets;
  std::map<int, Client> clients;

  std::map<int, int> cgiToClient; // to track the cgi fds

  void sendResponse(int fd);
  void resetClient(Client &client);

public:
  ServerManager(const std::vector<ServerConfig> &configs);
  ~ServerManager();

  void run();
  void acceptNewConnection(int listeningFd);
  void closeClientConnection(int clientFd);
  bool isListeningSocket(int fd) const;
  void handleClientData(int fd);
  bool receiveNetworkData(int fd, Client &client);
  void handleBody(Client &client);
  void prepareResponse(Client &client);

  // track and manage CGI fds
  bool isCgi_fd(int fd) const;
  void handleCgiOutput(int cgiFd);
};
