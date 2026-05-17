#include "SessionManager.hpp"

SessionManager::SessionManager()
{
}

SessionManager::~SessionManager()
{
}

std::string SessionManager::createSession()
{
  std::ostringstream oss;

  oss << "sess_" << std::rand() % 1000000 << "_" << std::rand() % 1000000;

  std::string id = oss.str();
  sessions[id] = "light";
  return id;
}

bool SessionManager::hasSession(const std::string &id) const
{
  return sessions.find(id) != sessions.end();
}

std::string SessionManager::getTheme(const std::string &id)
{
  if (hasSession(id))
    return sessions[id];
  return "light";
}

void SessionManager::setTheme(const std::string &id, const std::string &theme)
{
  if (hasSession(id) && (theme == "light" || theme == "dark"))
    sessions[id] = theme;
}
