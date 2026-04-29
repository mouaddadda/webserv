#pragma once

#include <ctime>
#include "HttpParser.hpp"

class Client
{
private:
  int fd;
  time_t lastActiveTime;

  HttpParser parser;
  HttpRequest request;
  int serverListenFd;

public:
  Client();
  Client(int fd, int serverListenFd);
  ~Client();

  int getFd() const;
  time_t getLastActiveTime() const;
  void updateLastActiveTime();
  HttpParser &getParser();
  HttpRequest &getRequest();
  int getServerListenFd() const;
};
