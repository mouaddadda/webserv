#pragma once

#include <string>
#include <dirent.h>
#include <sys/stat.h>
#include <iostream>
#include <sstream>
#include "StringUtils.hpp"

class AutoIndexGenerator
{

private:
  AutoIndexGenerator();

public:
  static std::string generate(const std::string &physicalPath, const std::string &requestPath);
};
