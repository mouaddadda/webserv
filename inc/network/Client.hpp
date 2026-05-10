#pragma once

#include <ctime>
#include "HttpParser.hpp"
#include "HttpResponse.hpp"

class Client
{
private:
  int fd;
  time_t lastActiveTime;

  HttpParser parser;
  HttpRequest request;
  HttpResponse response;
  int serverListenFd;

  // to handel the CGI
  bool isCgi;
  std::string cgiPath;

public:
  Client();
  Client(int fd, int serverListenFd);
  ~Client();

  int getFd() const;
  time_t getLastActiveTime() const;
  void updateLastActiveTime();
  HttpParser &getParser();
  HttpRequest &getRequest();
  bool getIsCgi() const;
  void setIsCgi(bool isCgi);
  const std::string &getCgiPath() const;
  void setCgiPath(const std::string &path);
  int getServerListenFd() const;
  HttpResponse &getResponse();
};
