#pragma once

#include <string>
#include <map>
#include <vector>
#include "BodyTracker.hpp"

enum ParseState
{
  REQUEST_LINE,
  HEADERS,
  HEADERS_DONE,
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
  std::string query;
  std::map<std::string, std::string> cookies;

  int routeStatusCode;
  std::string routedPath;
  std::string savedFilePath;
  std::string redirectUrl;
  long maxBodySize;

  std::vector<char> body;
  BodyTracker tracker;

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
  int getRouteStatusCode() const;
  const std::string &getSavedFilePath() const;
  BodyTracker &getTracker();
  const std::string &getRoutedPath() const;
  const std::string &getRedirectUrl() const;
  long getMaxBodySize() const;
  const std::map<std::string, std::string> &getCookies() const;
  std::string getCookie(const std::string &key) const;

  // Setters
  void setState(ParseState state);
  void setMethod(const std::string &method);
  void setPath(const std::string &path);
  void setVersion(const std::string &version);
  void setHeader(const std::string &key, const std::string &value);
  void appendToBody(const std::vector<char> &data);
  void setQuery(const std::string &query);
  void setRouteStatusCode(int code);
  void setSavedFilePath(const std::string &path);
  void setRoutedPath(const std::string &path);
  void setRedirectUrl(const std::string &url);
  void setMaxBodySize(long size);
  void addCookie(const std::string &key, const std::string &value);

  bool isKeepAlive() const;
};
