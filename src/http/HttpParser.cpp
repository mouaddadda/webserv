#include "HttpParser.hpp"

HttpParser::HttpParser()
{
}

HttpParser::~HttpParser()
{
}

void HttpParser::parser(HttpRequest &request, const std::vector<char> &data)
{

  if (request.getState() == REQUEST_LINE || request.getState() == HEADERS)
    buffer.append(data.begin(), data.end());

  else if (request.getState() == BODY)
  {
    if (request.getIsChunked())
      buffer.append(data.begin(), data.end());
    else
      request.appendToBody(data);
  }

  if (request.getState() == REQUEST_LINE)
    parseRequestLine(request);

  if (request.getState() == HEADERS)
    parseHeaders(request);

  if (request.getState() == BODY)
    parseBody(request);
}

void HttpParser::parseRequestLine(HttpRequest &request)
{
  size_t lineEnd = buffer.find("\r\n");

  if (lineEnd == std::string::npos)
    return;

  std::string requestLine = buffer.substr(0, lineEnd);
  std::vector<std::string> parts = stringSplit(requestLine, " ");

  if (parts.size() != 3)
    return request.setState(ERROR_STATE);

  request.setMethod(parts[0]);
  request.setVersion(parts[2]);

  std::string fullUrl = parts[1];
  size_t queryPos = fullUrl.find("?");

  if (queryPos == std::string::npos)
  {
    request.setPath(fullUrl);
    request.setQuery("");
  }
  else
  {
    request.setPath(fullUrl.substr(0, queryPos));
    request.setQuery(fullUrl.substr(queryPos + 1));
  }

  request.setState(HEADERS);
  buffer.erase(0, lineEnd + 2);
}

void HttpParser::handleHeaderEnd(HttpRequest &request)
{

  std::map<std::string, std::string> headers = request.getHeaders();

  if (request.getVersion() == "HTTP/1.1" && headers.find("Host") == headers.end()) // if the  host  is missing on this  spicific  http vers then  its  a  error
    return request.setState(ERROR_STATE);

  if (request.getIsChunked() && headers.find("Content-Length") != headers.end()) // if the  request is chunked and  has content length  its  a  error because  the content length is not valid for chunked requests
    return request.setState(ERROR_STATE);

  request.setState(BODY);

  if (buffer.empty())
    return;

  std::vector<char> leftOver(buffer.begin(), buffer.end());
  request.appendToBody(leftOver);
  buffer.clear();
}

void HttpParser::parseHeaders(HttpRequest &request)
{

  size_t headerEnd = buffer.find("\r\n");

  while (headerEnd != std::string::npos)
  {
    std::string line = buffer.substr(0, headerEnd);

    if (line.empty())
      return handleHeaderEnd(request); // this  in case  there  is no  header , take  everything  to the body and  start  parsing the body or  we are  on the end  of the headers

    size_t pos = line.find(":");

    if (pos == std::string::npos)
      return request.setState(ERROR_STATE);

    std::string key = StringTrim(line.substr(0, pos));
    std::string value = StringTrim(line.substr(pos + 1));

    if (!key.empty())
      request.setHeader(key, value);

    if (key == "Content-Length")
    {
      char *endptr;

      request.setContentLength(std::strtoul(value.c_str(), &endptr, 10));

      if (*endptr != '\0' || value.c_str() == endptr) // if there are  non numeric characters in the content length value then  its  an error
        return request.setState(ERROR_STATE);
    }

    if (key == "Transfer-Encoding" && value == "chunked")
      request.setIsChunked(true);

    buffer.erase(0, headerEnd + 2); // here  we remove  the header from the buffer line and  we  add +2  to remove the  remaning parts \r\n

    headerEnd = buffer.find("\r\n");
  }
}

void HttpParser::parseChunkedBody(HttpRequest &request)
{
  while (true)
  {
    size_t pos = buffer.find("\r\n");

    if (pos == std::string::npos)
      return;

    std::string chunkSizeStr = buffer.substr(0, pos); // get the  hexa  chunks size

    size_t chunkSize = std::strtoul(chunkSizeStr.c_str(), NULL, 16); // convert  the  hexa  chunk size to decimal

    if (chunkSize == 0)
    {
      buffer.erase(0, pos + 2); // remove the  last chunk size and the  following \r\n(+2)
      request.setState(COMPLETE);
      return;
    }

    if (buffer.size() < pos + 2 + chunkSize + 2) // here  we  check if the buffer contains the  complete chunk (chunk size + \r\n + the expected chunk data + \r\n)
      return;

    std::string chunkData = buffer.substr(pos + 2, chunkSize); // here  we  substract  the  chunked  data
    request.appendToBody(std::vector<char>(chunkData.begin(), chunkData.end()));
    buffer.erase(0, pos + 2 + chunkSize + 2);
  }
}

void HttpParser::parseBody(HttpRequest &request)
{
  if (request.getIsChunked())
    return parseChunkedBody(request);
  else if (request.getContentLength() > 0)
  {
    if (request.getBody().size() >= request.getContentLength())
      request.setState(COMPLETE);
  }
  else
    request.setState(COMPLETE);
}
