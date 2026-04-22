#include "StringUtils.hpp"

std::vector<std::string> StringSplit(std::string str, const std::string &delimiter)
{
  size_t pos = 0;
  std::string data;
  std::vector<std::string> result;

  while ((pos = str.find(delimiter)) != std::string::npos)
  {
    data = str.substr(0, pos);

    if (!data.empty())
      result.push_back(data);

    str.erase(0, pos + delimiter.length());
  }

  if (!str.empty())
    result.push_back(str);

  return result;
}
