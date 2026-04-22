#pragma once

#include "HttpRequest.hpp"
#include <string>
#include <vector>
#include <StringUtils.hpp>

class HttpParser
{
private:
  std::string buffer;
  void HandleHeaderEnd(HttpRequest &request);
  void parseRequestLine(HttpRequest &request);
  void parseHeaders(HttpRequest &request);
  void parseBody(HttpRequest &request);

public:
  HttpParser();
  ~HttpParser();

  void parser(HttpRequest &request, const std::vector<char> &data);
};
