#include "HttpParser.hpp"

HttpParser::HttpParser()
{
}

HttpParser::~HttpParser()
{
}

FileUploader &HttpParser::getUploader()
{
  return uploader;
}

void HttpParser::feed(const std::vector<char> &data)
{
  buffer.append(data.begin(), data.end());
}

void HttpParser::parse(HttpRequest &request)
{
  if (request.getState() == REQUEST_LINE)
    parseRequestLine(request);
  if (request.getState() == HEADERS)
    parseHeaders(request);
  if (request.getState() == BODY)
  {

    long limit = request.getMaxBodySize();
    if (limit > 0 && (request.getTracker().getBytesReceived() + buffer.size()) > static_cast<size_t>(limit))
    {
      uploader.deleteFile();
      buffer.clear();
      request.setRouteStatusCode(413);
      request.setHeader("Connection", "close");
      request.setState(ERROR_STATE);
      return;
    }

    parseBody(request);
  }
}

void HttpParser::parseRequestLine(HttpRequest &request)
{
  size_t lineEnd = buffer.find("\r\n");
  if (lineEnd == std::string::npos)
    return;

  std::string requestLine = buffer.substr(0, lineEnd);
  std::vector<std::string> parts = stringSplit(requestLine, " ");

  if (parts.size() != 3)
  {
    request.setRouteStatusCode(400);
    request.setState(ERROR_STATE);
    return;
  }

  if (parts[2] != "HTTP/1.1")
  {
    request.setRouteStatusCode(505);
    request.setState(ERROR_STATE);
    return;
  }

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
  const std::map<std::string, std::string> &headers = request.getHeaders();
  BodyTracker &tracker = request.getTracker();

  if (headers.find("Host") == headers.end())
  {
    request.setRouteStatusCode(400);
    request.setState(ERROR_STATE);
    return;
  }

  if (headers.find("Cookie") != headers.end())
  {
    std::vector<std::string> cookiePairs = stringSplit(headers.find("Cookie")->second, ";");
    for (size_t i = 0; i < cookiePairs.size(); ++i)
    {
      std::string pair = cookiePairs[i];
      size_t eq = pair.find('=');
      if (eq != std::string::npos)
      {
        std::string cKey = StringTrim(pair.substr(0, eq));
        std::string cVal = StringTrim(pair.substr(eq + 1));

        request.addCookie(cKey, cVal);
      }
    }
  }

  if (headers.find("Content-Type") != headers.end() && headers.find("Content-Type")->second.find("multipart/form-data") != std::string::npos)
  {
    tracker.setHasBoundary(true);
    size_t boundaryPos = headers.find("Content-Type")->second.find("boundary=");
    if (boundaryPos != std::string::npos)
      tracker.setBoundary(headers.find("Content-Type")->second.substr(boundaryPos + 9));
    else
      return request.setState(ERROR_STATE), request.setRouteStatusCode(400);
  }

  if (headers.find("Transfer-Encoding") != headers.end() && headers.find("Transfer-Encoding")->second.find("chunked") != std::string::npos)
  {
    tracker.setType(CHUNKED);
  }
  else if (headers.find("Content-Length") != headers.end())
  {
    char *endptr;
    tracker.setType(LENGTH);
    const std::string &clStr = headers.find("Content-Length")->second;
    tracker.setContentLength(std::strtoul(clStr.c_str(), &endptr, 10));

    if (*endptr != '\0' || clStr.c_str() == endptr)
      return request.setState(ERROR_STATE), request.setRouteStatusCode(400);
  }
  else
  {
    tracker.setType(NONE);
    tracker.setComplete(true);
  }

  request.setState(HEADERS_DONE);
}

void HttpParser::parseHeaders(HttpRequest &request)
{
  while (true)
  {
    size_t headerEnd = buffer.find("\r\n");
    if (headerEnd == std::string::npos)
      return;

    std::string line = buffer.substr(0, headerEnd);

    if (line.empty())
    {
      buffer.erase(0, 2); // remove final \r\n
      return handleHeaderEnd(request);
    }

    size_t pos = line.find(":");
    if (pos == std::string::npos)
      return request.setState(ERROR_STATE);

    std::string key = StringTrim(line.substr(0, pos));
    std::string value = StringTrim(line.substr(pos + 1));

    if (!key.empty())
      request.setHeader(key, value);

    buffer.erase(0, headerEnd + 2);
  }
}

void HttpParser::prepareBodyDestination(HttpRequest &request, const std::string &rootPath)
{
  BodyTracker &tracker = request.getTracker();

  if (tracker.getHasBoundary())
    return request.setSavedFilePath(rootPath);

  std::map<std::string, std::string> headers = request.getHeaders();

  std::string ext = ".txt";

  if (headers.find("Content-Type") != headers.end())
    ext = uploader.extractExtension(headers["Content-Type"]);

  std::string safePath = uploader.buildUniquePath(rootPath, "", ext);

  request.setSavedFilePath(safePath);
  if (!uploader.openFile(safePath))
    return request.setState(ERROR_STATE), request.setRouteStatusCode(400);
}

void HttpParser::parseBody(HttpRequest &request)
{
  BodyTracker &tracker = request.getTracker();

  if (tracker.getHasBoundary())
    return parseMultipartBody(request);

  if (tracker.getType() == CHUNKED)
    parseChunkedBody(request);
  else if (tracker.getType() == LENGTH)
    parseLengthBody(request);

  if (tracker.getComplete())
    request.setState(COMPLETE);
}

void HttpParser::parseMultipartBody(HttpRequest &request)
{
  BodyTracker &tracker = request.getTracker();

  if (!tracker.getParsingFileBody())
    parseBoundary(request);

  if (tracker.getParsingFileBody())
    parseMultipartFileData(request);
}

void HttpParser::parseBoundary(HttpRequest &request)
{
  BodyTracker &tracker = request.getTracker();

  size_t chunkHeaderEnd = buffer.find("\r\n\r\n");
  if (chunkHeaderEnd == std::string::npos)
    return;

  std::string subHeader = buffer.substr(0, chunkHeaderEnd);
  size_t filePos = subHeader.find("filename=\"");

  if (filePos != std::string::npos)
  {
    size_t start = filePos + 10;
    size_t end = subHeader.find("\"", start);

    std::string fileName = "";

    if (end != std::string::npos)
      fileName = subHeader.substr(start, end - start);

    uploader.openFile(FileUploader::buildUniquePath(request.getSavedFilePath(), fileName, ".txt"));
  }

  buffer.erase(0, chunkHeaderEnd + 4);
  tracker.setParsingFileBody(true);
}

void HttpParser::parseMultipartFileData(HttpRequest &request)
{
  BodyTracker &tracker = request.getTracker();
  std::string endBoundary = "\r\n--" + tracker.getBoundary();

  size_t endPos = buffer.find(endBoundary);

  if (endPos != std::string::npos)
  {
    uploader.writeData(buffer.data(), endPos);
    uploader.closeFile();
    buffer.erase(0, endPos + endBoundary.length());

    if (buffer.size() >= 2 && buffer.substr(0, 2) == "--") //  on the end of eash part  in the form data  we get  the boudry  text but with extra --  in the end
    {
      request.setState(COMPLETE);
      buffer.clear();
    }
    else
      tracker.setParsingFileBody(false); //  we reset it to false  so  we  can handel  if ther  is  another file on the same multipart  data
  }
  else
  {
    if (buffer.size() > endBoundary.length()) // here  i check if ther  is data long then  the bondary
    {
      size_t toWrite = buffer.size() - endBoundary.length(); // the boundry always is in the end  so i extract  the remaining  data in the  start
      uploader.writeData(buffer.data(), toWrite);
      buffer.erase(0, toWrite);
    }
  }
}

void HttpParser::parseChunkedBody(HttpRequest &request)
{
  BodyTracker &tracker = request.getTracker();

  while (!buffer.empty() && request.getState() != ERROR_STATE && !tracker.getComplete())
  {
    if (tracker.getWaitingForChunkSize())
    {
      if (!processChunkSize(request))
        break;
    }
    else
    {
      if (!processChunkData(request))
        break;
    }
  }
}

bool HttpParser::processChunkSize(HttpRequest &request)
{
  BodyTracker &tracker = request.getTracker();

  size_t pos = buffer.find("\r\n");

  if (pos == std::string::npos)
    return false; // still we  didint  get the full data to extract  the hexa size

  std::string chunkSizeStr = buffer.substr(0, pos);

  char *endptr = NULL;

  size_t size = std::strtoul(chunkSizeStr.c_str(), &endptr, 16);

  if (*endptr != '\0' && *endptr != '\r' && *endptr != ' ')
  {
    request.setRouteStatusCode(400);
    request.setState(ERROR_STATE);
    return false;
  }

  tracker.setCurrentChunkSize(size);
  tracker.setWaitingForChunkSize(false);
  buffer.erase(0, pos + 2);

  if (size == 0)
  {
    if (buffer.size() >= 2 && buffer.substr(0, 2) == "\r\n")
      buffer.erase(0, 2);
    tracker.setComplete(true);
    uploader.closeFile();
    return false;
  }
  return true;
}

bool HttpParser::processChunkData(HttpRequest &request)
{
  BodyTracker &tracker = request.getTracker();

  size_t needed = tracker.getCurrentChunkSize();
  size_t available = buffer.size();

  if (available == 0)
    return false;

  size_t toProcess = std::min(needed, available);

  uploader.writeData(buffer.data(), toProcess);
  buffer.erase(0, toProcess);

  tracker.setCurrentChunkSize(needed - toProcess);

  if (tracker.getCurrentChunkSize() == 0)
  {
    if (buffer.size() >= 2)
    {
      if (buffer.substr(0, 2) != "\r\n")
      {
        request.setState(ERROR_STATE);
        request.setRouteStatusCode(400);
        return false;
      }
      buffer.erase(0, 2);
      tracker.setWaitingForChunkSize(true);
      return true;
    }
    return false;
  }

  return true;
}

void HttpParser::parseLengthBody(HttpRequest &request)
{
  BodyTracker &tracker = request.getTracker();

  size_t remaining = tracker.getContentLength() - tracker.getBytesReceived();
  size_t available = buffer.size();
  size_t toProcess = std::min(available, remaining);

  if (toProcess > 0)
  {
    uploader.writeData(buffer.data(), toProcess);
    buffer.erase(0, toProcess);
    tracker.setBytesReceived(tracker.getBytesReceived() + toProcess);
  }

  if (tracker.getBytesReceived() >= tracker.getContentLength())
  {
    tracker.setComplete(true);
    uploader.closeFile();
  }
}
