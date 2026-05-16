#include "Client.hpp"

Client::Client() : fd(-1), lastActiveTime(std::time(NULL)), isCgi(false), 
cgiReadFd(-1), cgiPid(-1) 
{
}

Client::Client(int fd, int serverListenFd) : fd(fd), lastActiveTime(std::time(NULL)), 
serverListenFd(serverListenFd), isCgi(false), cgiReadFd(-1), cgiPid(-1) 
{
}

Client::~Client()
{
}

int Client::getFd() const
{
  return fd;
}

time_t Client::getLastActiveTime() const
{
  return lastActiveTime;
}

void Client::updateLastActiveTime()
{
  lastActiveTime = time(NULL);
}

HttpParser &Client::getParser()
{
  return parser;
}

HttpRequest &Client::getRequest()
{
  return request;
}

int Client::getServerListenFd() const
{
  return serverListenFd;
}

bool Client::getIsCgi() const
{
  return isCgi;
}

void Client::setIsCgi(bool isCgi)
{
  this->isCgi = isCgi;
}

const std::string &Client::getCgiPath() const
{
  return cgiPath;
}

void Client::setCgiPath(const std::string &path)
{
  cgiPath = path;
}

HttpResponse &Client::getResponse()
{
  return response;
}

int Client::getCgiReadFd() const
{
    return cgiReadFd;
}

void Client::setCgiReadFd(int fd)
{
    cgiReadFd = fd;
}

pid_t Client::getCgiPid() const
{
    return cgiPid;
}

void Client::setCgiPid(pid_t pid)
{
    cgiPid = pid;
}

std::string &Client::getCgiBuffer()
{
    return cgi_output;
}
