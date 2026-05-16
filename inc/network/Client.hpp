#pragma once

#include <ctime>
#include "HttpParser.hpp"
#include "HttpResponse.hpp"

#define CGI_TIMEOUT_SECONDS 5

class Client
{
private:
  int fd;
  time_t lastActiveTime;

  HttpParser parser;
  HttpRequest request;
  HttpResponse response;
  int serverListenFd;

  // to handel the CGI TRACK A
  bool isCgi;
  std::string cgiPath;
  int         cgiReadFd;
  pid_t       cgiPid;
  std::string cgi_output; // or std::vector<char>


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

  int getCgiReadFd() const;
  void setCgiReadFd(int fd);
  pid_t getCgiPid() const;
  void setCgiPid(pid_t pid);
  std::string& getCgiBuffer();
};
