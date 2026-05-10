#pragma once

#include <string>
#include <iostream>
#include "HttpResponse.hpp"
#include "Client.hpp"
#include "ServerConfig.hpp"

class ResponseBuilder
{

private:
  static std::string getMimeType(const std::string &path);
  static void buildErrorResponse(int statusCode, HttpResponse &response);
  static void buildStaticFileResponse(const std::string &path, HttpResponse &response);
  static void buildDeleteResponse(const std::string &path, HttpResponse &response);

  static void buildAutoIndexResponse(const std::string &physicalPath, const std::string &requestPath, HttpResponse &response);

public:
  static void generateResponse(Client &client , ServerConfig &serverConfig);
};
