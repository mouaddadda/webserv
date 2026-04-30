#pragma once

#include <string>
#include <map>
#include <vector>

enum ParseState
{
  REQUEST_LINE,
  HEADERS,
  BODY,
  COMPLETE,
  ERROR_STATE
};

class HttpRequest
{

private:
  ParseState state;
  std::string method;
  std::string path;
  std::string version;
  std::map<std::string, std::string> headers;
  std::vector<char> body;
  std::string query;
  size_t contentLength;
  bool isChunked;

public:
  HttpRequest();

  // Getters
  ParseState getState() const;
  const std::string &getMethod() const;
  const std::string &getPath() const;
  const std::string &getVersion() const;
  const std::map<std::string, std::string> &getHeaders() const;
  const std::vector<char> &getBody() const;
  const std::string &getQuery() const;
  size_t getContentLength() const;
  bool getIsChunked() const;

  // Setters
  void setState(ParseState state);
  void setMethod(const std::string &method);
  void setPath(const std::string &path);
  void setVersion(const std::string &version);
  void setHeader(const std::string &key, const std::string &value);
  void appendToBody(const std::vector<char> &data);
  void setQuery(const std::string &query);
  void setContentLength(size_t length);
  void setIsChunked(bool isChunked);
};
