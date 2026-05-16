#pragma once

#include <ctime>
#include <sys/socket.h>

#include "HttpParser.hpp"
#include "HttpResponse.hpp"
#include "Defaults.hpp"
#include "ServerConfig.hpp"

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
  int cgiReadFd;
  pid_t cgiPid;
  std::string cgi_output; // or std::vector<char>

public:
  Client();
  Client(int fd, int serverListenFd);
  ~Client();

  // Getters
  int getFd() const;
  time_t getLastActiveTime() const;
  HttpParser &getParser();
  HttpRequest &getRequest();
  bool getIsCgi() const;
  const std::string &getCgiPath() const;
  void setCgiPath(const std::string &path);
  int getServerListenFd() const;
  HttpResponse &getResponse();
  int getCgiReadFd() const;
  pid_t getCgiPid() const;
  std::string &getCgiBuffer();

  // Setters
  void setIsCgi(bool isCgi);
  void setCgiReadFd(int fd);
  void setCgiPid(pid_t pid);

  void updateLastActiveTime();
  bool readRequestData();
  void processRequestData(ServerConfig &serverCfg);
  bool sendResponseData();
};
