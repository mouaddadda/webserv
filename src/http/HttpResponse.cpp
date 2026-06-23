#include "HttpResponse.hpp"

HttpResponse::HttpResponse() : statusCode(200), statusMessage("OK"), bytesSent(0), totalBytesToSend(0), isReady(false)
{
}

HttpResponse::HttpResponse(const HttpResponse &other) : statusCode(other.statusCode), statusMessage(other.statusMessage), headers(other.headers), responseBuffer(other.responseBuffer), bytesSent(other.bytesSent), totalBytesToSend(other.totalBytesToSend), isReady(other.isReady) {}

HttpResponse &HttpResponse::operator=(const HttpResponse &other)
{
  if (this != &other)
  {
    statusCode = other.statusCode;
    statusMessage = other.statusMessage;
    headers = other.headers;
    responseBuffer = other.responseBuffer;
    bytesSent = other.bytesSent;
    totalBytesToSend = other.totalBytesToSend;
    isReady = other.isReady;
  }
  return *this;
}

HttpResponse::~HttpResponse()
{
  if (fileStream.is_open())
    fileStream.close();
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
  cookiesToSet.clear();

  if (fileStream.is_open())
    fileStream.close();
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
  case 408:
    return "Request Timeout";
  case 413:
    return "Payload Too Large";
  case 500:
    return "Internal Server Error";
  case 501:
    return "Not Implemented";
  case 504:
    return "Gateway Timeout";
  case 505:
    return "HTTP Version Not Supported";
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

void HttpResponse::setBody(const std::string &bodyStr)
{
  std::vector<char> data(bodyStr.begin(), bodyStr.end());
  setBody(data);
}

void HttpResponse::setBody(const std::vector<char> &bodyData)
{
  responseBuffer.clear();

  std::ostringstream lengthStr;
  lengthStr << bodyData.size();
  setHeader("Content-Length", lengthStr.str());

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

void HttpResponse::addCookie(const std::string &cookieString)
{
  cookiesToSet.push_back(cookieString);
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
  return (isReady && responseBuffer.empty() && !isFileStreamOpen());
}

bool HttpResponse::openFileStream(const std::string &path)
{
  if (fileStream.is_open())
    fileStream.close();

  fileStream.open(path.c_str(), std::ios::binary);

  return fileStream.is_open();
}

void HttpResponse::closeFileStream()
{
  if (fileStream.is_open())
    fileStream.close();
}

std::ifstream &HttpResponse::getFileStream()
{
  return fileStream;
}

bool HttpResponse::isFileStreamOpen() const
{
  return fileStream.is_open();
}

void HttpResponse::appendToBuffer(const char *data, size_t length)
{
  responseBuffer.insert(responseBuffer.end(), data, data + length);
}

void HttpResponse::eraseFromBuffer(size_t length)
{
  if (length <= responseBuffer.size())
    responseBuffer.erase(responseBuffer.begin(), responseBuffer.begin() + length);
}

void HttpResponse::buildResponseBuffer()
{
  std::ostringstream headerStream;

  headerStream << "HTTP/1.1 " << statusCode << " " << statusMessage << "\r\n";

  for (std::map<std::string, std::string>::const_iterator it = headers.begin(); it != headers.end(); ++it)
    headerStream << it->first << ": " << it->second << "\r\n";

  for (size_t i = 0; i < cookiesToSet.size(); ++i)
    headerStream << "Set-Cookie: " << cookiesToSet[i] << "\r\n";

  headerStream << "\r\n";

  std::string headerStr = headerStream.str();

  responseBuffer.insert(responseBuffer.begin(), headerStr.begin(), headerStr.end());

  totalBytesToSend = responseBuffer.size();

  bytesSent = 0;

  isReady = true;
}
