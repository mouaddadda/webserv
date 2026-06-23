#include "HttpRequest.hpp"

HttpRequest::HttpRequest() : state(REQUEST_LINE), routeStatusCode(200), maxBodySize(0)
{
}

// Getters

ParseState HttpRequest::getState() const
{
  return state;
}

const std::string &HttpRequest::getMethod() const
{
  return method;
}

const std::string &HttpRequest::getPath() const
{
  return path;
}

const std::string &HttpRequest::getVersion() const
{
  return version;
}

const std::map<std::string, std::string> &HttpRequest::getHeaders() const
{
  return headers;
}

const std::vector<char> &HttpRequest::getBody() const
{
  return body;
}

const std::string &HttpRequest::getQuery() const
{
  return query;
}

int HttpRequest::getRouteStatusCode() const
{
  return routeStatusCode;
}

const std::string &HttpRequest::getSavedFilePath() const
{
  return savedFilePath;
}

BodyTracker &HttpRequest::getTracker()
{
  return tracker;
}

const std::string &HttpRequest::getRoutedPath() const
{
  return routedPath;
}

const std::string &HttpRequest::getRedirectUrl() const
{
  return redirectUrl;
}

long HttpRequest::getMaxBodySize() const
{
  return maxBodySize;
}

const std::map<std::string, std::string> &HttpRequest::getCookies() const
{
  return cookies;
}

std::string HttpRequest::getCookie(const std::string &key) const
{
  std::map<std::string, std::string>::const_iterator it = cookies.find(key);
  if (it != cookies.end())
    return it->second;
  return "";
}

// Setters

void HttpRequest::setMethod(const std::string &method)
{
  this->method = method;
}

void HttpRequest::setPath(const std::string &path)
{
  this->path = path;
}

void HttpRequest::setVersion(const std::string &version)
{
  this->version = version;
}

void HttpRequest::setState(ParseState state)
{
  this->state = state;
}

void HttpRequest::setHeader(const std::string &key, const std::string &value)
{
  headers[key] = value;
}

void HttpRequest::setQuery(const std::string &query)
{
  this->query = query;
}

void HttpRequest::setRouteStatusCode(int code)
{
  routeStatusCode = code;
}

void HttpRequest::setSavedFilePath(const std::string &path)
{
  savedFilePath = path;
}

void HttpRequest::appendToBody(const std::vector<char> &data)
{
  body.insert(body.end(), data.begin(), data.end());
}

void HttpRequest::setRoutedPath(const std::string &path)
{
  routedPath = path;
}

void HttpRequest::setRedirectUrl(const std::string &url)
{
  redirectUrl = url;
}

void HttpRequest::setMaxBodySize(long size)
{
  maxBodySize = size;
}

void HttpRequest::addCookie(const std::string &key, const std::string &value)
{
  cookies[key] = value;
}

bool HttpRequest::isKeepAlive() const
{
  std::map<std::string, std::string>::const_iterator it = headers.find("Connection");

  if (it != headers.end())
  {
    if (it->second == "close")
      return false;
    if (it->second == "keep-alive")
      return true;
  }

  return (version == "HTTP/1.1");
}
