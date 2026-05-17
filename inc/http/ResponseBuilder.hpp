#pragma once


#include <sys/stat.h>

#include "HttpResponse.hpp"
#include "Client.hpp"
#include "ErrorPageGenerator.hpp"
#include "ServerConfig.hpp"
#include "SessionManager.hpp"
#include "CgiHandler.hpp"
#include "AutoIndexGenerator.hpp"

class ResponseBuilder
{

private:
  static std::string getMimeType(const std::string &path);

  static void buildStaticFileResponse(const std::string &path, HttpResponse &response, const ServerConfig &serverCfg);
  static void buildDeleteResponse(const std::string &path, HttpResponse &response, const ServerConfig &serverCfg);
  static void buildAutoIndexResponse(const std::string &physicalPath, const std::string &requestPath, HttpResponse &response , const ServerConfig &serverCfg);

public:
  static void generateResponse(Client &client, const ServerConfig &serverCfg, SessionManager &sessionManager);
  static void buildErrorResponse(int statusCode, HttpResponse &response, const ServerConfig &serverCfg);

};
