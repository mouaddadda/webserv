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
    request.appendToBody(data);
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
  std::vector<std::string> parts = StringSplit(requestLine, " ");

  if (parts.size() != 3)
    return request.setState(ERROR_STATE);

  request.setMethod(parts[0]);
  request.setPath(parts[1]);
  request.setVersion(parts[2]);
  request.setState(HEADERS);
  buffer.erase(0, lineEnd + 2);
};

void HttpParser::HandleHeaderEnd(HttpRequest &request)
{
  request.setState(BODY);

  if (buffer.empty())
    return;

  std::vector<char> leftOver(buffer.begin(), buffer.end());
  request.appendToBody(leftOver);
  buffer.clear();
};

void HttpParser::parseHeaders(HttpRequest &request)
{

  size_t headerEnd = buffer.find("\r\n");

  while (headerEnd != std::string::npos)
  {
    std::string line = buffer.substr(0, headerEnd);

    if (line.empty())
      return HandleHeaderEnd(request);

    size_t pos = line.find(":");

    if (pos == std::string::npos)
      return request.setState(ERROR_STATE);

    std::string key = StringTrim(line.substr(0, pos));
    std::string value = StringTrim(line.substr(pos + 1));

    if (!key.empty() && !value.empty())
      request.setHeader(key, value);

    buffer.erase(0, headerEnd + 2);
    headerEnd = buffer.find("\r\n");
  }
};

void HttpParser::parseBody(HttpRequest &request)
{
  (void)request;
}
