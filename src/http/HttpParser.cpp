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
    BodyTracker &tracker = request.getTracker();

    if (tracker.getType() == LENGTH && (tracker.getBytesReceived() + buffer.size()) > tracker.getContentLength())
    {
      request.setRouteStatusCode(400);
      request.setHeader("Connection", "close");
      request.setState(ERROR_STATE);
      return;
    }

    long limit = request.getMaxBodySize();
    if (limit > 0 && (tracker.getBytesReceived() + buffer.size()) > static_cast<size_t>(limit))
    {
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

  if (parts[0] != "GET" && parts[0] != "POST" && parts[0] != "DELETE")
  {
    request.setRouteStatusCode(405);
    request.setHeader("Connection", "close");
    request.setState(ERROR_STATE);
    return;
  }

  if (parts[2] != "HTTP/1.1")
  {
    request.setRouteStatusCode(505);
    request.setHeader("Connection", "close");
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
  std::map<std::string, std::string> headers = request.getHeaders();
  BodyTracker &tracker = request.getTracker();

  if (request.getHeaders().find("Host") == request.getHeaders().end())
  {
    request.setRouteStatusCode(400);
    request.setHeader("Connection", "close");
    request.setState(ERROR_STATE);
    return;
  }

  std::map<std::string, std::string>::iterator itC = headers.find("Cookie");

  if (itC != headers.end())
  {
    std::vector<std::string> cookiePairs = stringSplit(itC->second, ";");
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

  std::map<std::string, std::string>::iterator it = headers.find("Content-Type");
  if (it != headers.end() && it->second.find("multipart/form-data") != std::string::npos)
  {
    tracker.setHasBoundary(true);
    size_t boundaryPos = it->second.find("boundary=");
    if (boundaryPos != std::string::npos)
      tracker.setBoundary(it->second.substr(boundaryPos + 9)); // if  there  is  a  boundary we  save it on the  tracker the number 9  is the lenght of the word 'boundary='
    else
      return request.setState(ERROR_STATE); // if  not  header  error
  }

  std::map<std::string, std::string>::iterator teIt = headers.find("Transfer-Encoding");
  std::map<std::string, std::string>::iterator clIt = headers.find("Content-Length");

  if (teIt != headers.end() && teIt->second.find("chunked") != std::string::npos)
  {
    tracker.setType(CHUNKED);
  }
  else if (clIt != headers.end())
  {
    char *endptr;
    tracker.setType(LENGTH);
    const std::string &clStr = clIt->second;
    tracker.setContentLength(std::strtoul(clStr.c_str(), &endptr, 10));

    if (*endptr != '\0' || clStr.c_str() == endptr)
      return request.setState(ERROR_STATE);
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

void HttpParser::prepareBodyDestination(HttpRequest &request, const std::string &rootPath)
{
  BodyTracker &tracker = request.getTracker();

  if (tracker.getHasBoundary())
    return request.setSavedFilePath(rootPath);

  std::map<std::string, std::string> headers = request.getHeaders();

  std::string ext = ".bin";

  if (headers.find("Content-Type") != headers.end())
    ext = uploader.extractExtension(headers["Content-Type"]);

  std::string safePath = uploader.buildUniquePath(rootPath, "", ext);

  request.setSavedFilePath(safePath);
  if (!uploader.openFile(safePath))
    return request.setState(ERROR_STATE);
}

// this to  extract  the coming  chunk  size
bool HttpParser::processChunkSize(HttpRequest &request)
{
  BodyTracker &tracker = request.getTracker();

  size_t pos = buffer.find("\r\n");

  if (pos == std::string::npos)
    return false; // still we  didint  get the full data to extract  the hexa size

  std::string chunkSizeStr = buffer.substr(0, pos);

  char *endptr; // we need this var  to know wher its  stops converting to  int

  size_t size = std::strtoul(chunkSizeStr.c_str(), &endptr, 16); // with this function we  can  convert  from hexa  to decimal number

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
    if (!tracker.getHasBoundary())
      uploader.closeFile();
    return false;
  }
  return true;
}

// this  to  extract  the  coming chunk  data
bool HttpParser::processChunkData(HttpRequest &request)
{
  BodyTracker &tracker = request.getTracker();

  size_t needed = tracker.getCurrentChunkSize();
  size_t available = buffer.size();

  if (available == 0)
    return false; // nothing in the buffer  yet  then wait fro more data

  size_t toProcess = std::min(needed, available); // this  to get the correct  value  if ther  is only 2000  in buffer  and the nedded is 8000  then we shold only parse the 2000 so we  dont  SEGV  when we  try to acces to read  8000

  if (!tracker.getHasBoundary())
  {
    uploader.writeData(buffer.data(), toProcess);
    buffer.erase(0, toProcess);
  }

  tracker.setBytesReceived(tracker.getBytesReceived() + toProcess);

  tracker.setCurrentChunkSize(needed - toProcess); //  here we  upladet how many  data  remain to process

  if (tracker.getCurrentChunkSize() == 0) // this  is  how chnuk  file is coming [Hex Size] + \r\n + [The Actual Data] + \r\n
  {
    if (buffer.size() >= 2)
    {
      if (buffer.substr(0, 2) != "\r\n")
      {
        request.setState(ERROR_STATE);
        return false;
      }
      buffer.erase(0, 2);
      tracker.setWaitingForChunkSize(true); // now  its the end of a  chunk  we  sit  it tru to read the nex t chunk
      return true;
    }
    return false; //  we shold wait  fot the \r\n to come
  }

  return true;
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

// in case  ther  is  a  content  length
void HttpParser::parseLengthBody(HttpRequest &request)
{
  BodyTracker &tracker = request.getTracker();

  size_t remaining = tracker.getContentLength() - tracker.getBytesReceived();
  size_t available = buffer.size();
  size_t toProcess = std::min(available, remaining);

  if (toProcess > 0)
  {
    if (!tracker.getHasBoundary())
    {
      uploader.writeData(buffer.data(), toProcess);
      buffer.erase(0, toProcess);
    }
    tracker.setBytesReceived(tracker.getBytesReceived() + toProcess); // here we  save  how  many  data  we have procces  until now
  }

  if (tracker.getBytesReceived() >= tracker.getContentLength())
  {
    tracker.setComplete(true);

    if (!tracker.getHasBoundary())
      uploader.closeFile();
  }
}

// related  to  parsing the  form multi part
void HttpParser::parseBoundary(HttpRequest &request)
{
  BodyTracker &tracker = request.getTracker();

  size_t chunkHeaderEnd = buffer.find("\r\n\r\n");
  if (chunkHeaderEnd == std::string::npos)
    return;

  std::string subHeader = buffer.substr(0, chunkHeaderEnd);
  size_t filePos = subHeader.find("filename=\"");

  std::cout << "Subheader: " << subHeader << std::endl;

  if (filePos != std::string::npos)
  {
    size_t start = filePos + 10;
    size_t end = subHeader.find("\"", start);

    std::string fileName = "";

    if (end != std::string::npos)
      fileName = subHeader.substr(start, end - start);

    std::cout << "Filename: " << fileName << std::endl;

    std::cout << "file path: " << FileUploader::buildUniquePath(request.getSavedFilePath(), fileName, ".bin") << std::endl;

    uploader.openFile(FileUploader::buildUniquePath(request.getSavedFilePath(), fileName, ".bin"));
  }

  buffer.erase(0, chunkHeaderEnd + 4);
  tracker.setBytesReceived(tracker.getBytesReceived() + chunkHeaderEnd + 4); //  the boundry it  shold  be counted  as part of the request  counted lenght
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

    tracker.setBytesReceived(tracker.getBytesReceived() + endPos);

    uploader.closeFile();

    buffer.erase(0, endPos + endBoundary.length());

    if (buffer.size() >= 2 && buffer.substr(0, 2) == "--") //  on the end of the form data  we get  the boudry  tex t but with extra --  in the end
    {
      request.setState(COMPLETE);
      buffer.clear();
    }
    else
      tracker.setParsingFileBody(false); //  we reset it to 0  so  we  can handel  if ther  is  another file on the same multipart  data
  }
  else
  {
    if (buffer.size() > endBoundary.length()) // here  i check if ther  is data long then  the bondary
    {
      size_t toWrite = buffer.size() - endBoundary.length(); // the boundry always is in the end  so i extract  the remaining  data in the  start
      uploader.writeData(buffer.data(), toWrite);

      tracker.setBytesReceived(tracker.getBytesReceived() + toWrite);

      buffer.erase(0, toWrite);
    }
  }
}

void HttpParser::parseMultipartBody(HttpRequest &request)
{
  BodyTracker &tracker = request.getTracker();

  if (!tracker.getParsingFileBody())
    parseBoundary(request);

  if (tracker.getParsingFileBody())
    parseMultipartFileData(request);
}
