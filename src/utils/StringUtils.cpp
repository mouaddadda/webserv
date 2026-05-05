#include "StringUtils.hpp"

std::vector<std::string> stringSplit(std::string str, const std::string &delimiter)
{
  size_t pos = 0;
  size_t start = 0;
  std::string data;
  std::vector<std::string> result;

  while ((pos = str.find(delimiter, start)) != std::string::npos)
  {
    data = str.substr(start, pos - start);

    if (!data.empty())
      result.push_back(data);

    start = pos + delimiter.length();
  }

  data = str.substr(start);
  if (!data.empty())
    result.push_back(data);

  return result;
}

std::string StringTrim(const std::string &str)
{
  size_t start = str.find_first_not_of(" \t\r\n");
  size_t end = str.find_last_not_of(" \t\r\n");

  if (start == std::string::npos || end == std::string::npos)
    return "";

  return str.substr(start, end - start + 1);
}
