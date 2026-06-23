#pragma once

#include <ctime>
#include <sys/socket.h>

#include "HttpParser.hpp"
#include "HttpResponse.hpp"
#include "Defaults.hpp"
#include "ServerConfig.hpp"
#include <sys/wait.h>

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
  int cgiWriteFd;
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
  int getServerListenFd() const;
  HttpResponse &getResponse();
  int getCgiReadFd() const;
  pid_t getCgiPid() const;
  std::string &getCgiBuffer();
  int getCgiWriteFd() const;

  // Setters
  void setIsCgi(bool isCgi);
  void setCgiReadFd(int fd);
  void setCgiPid(pid_t pid);
  void setCgiPath(const std::string &path);
  void setCgiWriteFd(int fd);

  void updateLastActiveTime();
  bool readRequestData();
  void processRequestData(ServerConfig &serverCfg);
  bool sendResponseData();
  void clearCgi();
};
