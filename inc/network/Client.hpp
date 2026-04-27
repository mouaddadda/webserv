#pragma once

#include <ctime>

class Client
{
private:
  int fd;
  time_t lastActiveTime;

public:
  Client();
  Client(int fd);
  ~Client();

  int getFd() const;
  time_t getLastActiveTime() const;
  void updateLastActiveTime();
};
