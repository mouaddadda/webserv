#include "Client.hpp"

Client::Client() : fd(-1), lastActiveTime(std::time(NULL))
{
}

Client::Client(int fd) : fd(fd), lastActiveTime(std::time(NULL))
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
