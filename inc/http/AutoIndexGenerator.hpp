#pragma once

#include <string>
#include <ctime>
#include <dirent.h>
#include <sys/stat.h>
#include <iostream>
#include <sstream>

class AutoIndexGenerator
{

private:
  AutoIndexGenerator();
  ~AutoIndexGenerator();

  static std::string formatSize(off_t size);
  static std::string formatDate(time_t time);

public:
  static std::string generate(const std::string &physicalPath, const std::string &requestPath);
};
