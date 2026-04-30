#include "HttpRequest.hpp"

HttpRequest::HttpRequest() : state(REQUEST_LINE), contentLength(0), isChunked(false)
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

size_t HttpRequest::getContentLength() const
{
  return contentLength;
}

bool HttpRequest::getIsChunked() const
{
  return isChunked;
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

void HttpRequest::setContentLength(size_t length)
{
  contentLength = length;
}

void HttpRequest::setIsChunked(bool isChunked)
{
  this->isChunked = isChunked;
}

void HttpRequest::appendToBody(const std::vector<char> &data)
{
  body.insert(body.end(), data.begin(), data.end());
}
