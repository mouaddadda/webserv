#pragma once

#include <map>
#include <string>
#include <cstdlib>
#include <sstream>

class SessionManager
{
private:
  std::map<std::string, std::string> sessions;

public:
  SessionManager();
  ~SessionManager();

  std::string createSession();
  bool hasSession(const std::string &id) const;
  std::string getTheme(const std::string &id);
  void setTheme(const std::string &id, const std::string &theme);
};
