#pragma once

#include <string>
#include <sstream>

class ErrorPageGenerator
{
private:
  ErrorPageGenerator();
  ~ErrorPageGenerator();

public:
  static std::string generateDefaultPage(int statusCode, std::string statusMessage);
};
