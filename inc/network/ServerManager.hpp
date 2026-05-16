#pragma once

#include <sys/epoll.h>
#include <cstdio>

#include "Socket.hpp"
#include "Client.hpp"
#include "ServerConfig.hpp"
#include "ResponseBuilder.hpp"
#include "CgiHandler.hpp"
#include "StringUtils.hpp"
#include "Defaults.hpp"



class ServerManager
{

private:
  int epollFd;
  std::map<int, ServerConfig> listeningSockets;
  std::map<int, Client> clients;

  std::map<int, int> cgiToClient;
  
  SessionManager sessionManager; 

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
