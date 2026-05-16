#pragma once

#include <vector>
#include <string>
#include <sys/stat.h>

std::vector<std::string> stringSplit(std::string str, const std::string &delimiter);

std::string StringTrim(const std::string &str);
bool fileExists(const std::string &path);
bool isDirectory(const std::string &path);
