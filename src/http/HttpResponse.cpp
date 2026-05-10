#include "HttpResponse.hpp"

HttpResponse::HttpResponse() : statusCode(200), statusMessage("OK"), bytesSent(0), totalBytesToSend(0), isReady(false)
{
}

HttpResponse::~HttpResponse()
{
}

void HttpResponse::clear()
{
  statusCode = 200;
  statusMessage.clear();
  headers.clear();
  responseBuffer.clear();
  bytesSent = 0;
  totalBytesToSend = 0;
  isReady = false;
}

std::string HttpResponse::getDefaultStatusMessage(int code) const
{
  switch (code)
  {
  case 200:
    return "OK";
  case 201:
    return "Created";
  case 204:
    return "No Content";
  case 301:
    return "Moved Permanently";
  case 400:
    return "Bad Request";
  case 403:
    return "Forbidden";
  case 404:
    return "Not Found";
  case 405:
    return "Method Not Allowed";
  case 413:
    return "Payload Too Large";
  case 500:
    return "Internal Server Error";
  case 501:
    return "Not Implemented";
  case 504:
    return "Gateway Timeout";
  default:
    return "Unknown Status";
  }
}

void HttpResponse::setStatusCode(int code)
{
  statusCode = code;
  statusMessage = getDefaultStatusMessage(code);
}

void HttpResponse::setHeader(const std::string &key, const std::string &value)
{
  headers[key] = value;
}

// Set a text-based body (like HTML or JSON)
void HttpResponse::setBody(const std::string &bodyStr)
{
  std::vector<char> data(bodyStr.begin(), bodyStr.end());
  setBody(data);
}

// Set a raw binary body (like an image)
void HttpResponse::setBody(const std::vector<char> &bodyData)
{
  responseBuffer.clear();

  // We don't put the body directly into the buffer yet,
  // because we need to build the headers first!
  // Instead, we reserve space for it and calculate the length.

  std::ostringstream lengthStr;
  lengthStr << bodyData.size();
  setHeader("Content-Length", lengthStr.str());

  // Temporarily store body in the buffer (we will prepend headers in buildResponseBuffer)
  responseBuffer = bodyData;
}

void HttpResponse::setIsReady(bool ready)
{
  isReady = ready;
}

void HttpResponse::addBytesSent(size_t bytes)
{
  bytesSent += bytes;
}

int HttpResponse::getStatusCode() const
{
  return statusCode;
}

bool HttpResponse::getIsReady() const
{
  return isReady;
}

size_t HttpResponse::getBytesSent() const
{
  return bytesSent;
}

size_t HttpResponse::getTotalBytesToSend() const
{
  return totalBytesToSend;
}

const std::vector<char> &HttpResponse::getResponseBuffer() const
{
  return responseBuffer;
}

bool HttpResponse::isComplete() const
{
  return (isReady && bytesSent >= totalBytesToSend);
}

void HttpResponse::buildResponseBuffer()
{
  std::ostringstream headerStream;

  headerStream << "HTTP/1.1 " << statusCode << " " << statusMessage << "\r\n";

  for (std::map<std::string, std::string>::const_iterator it = headers.begin(); it != headers.end(); ++it)
  {
    headerStream << it->first << ": " << it->second << "\r\n";
  }

  headerStream << "\r\n";

  std::string headerStr = headerStream.str();

  responseBuffer.insert(responseBuffer.begin(), headerStr.begin(), headerStr.end());

  totalBytesToSend = responseBuffer.size();
  bytesSent = 0;
  isReady = true;
}
