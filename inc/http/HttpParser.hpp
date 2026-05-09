#pragma once

#include <string>
#include <vector>
#include <cstdlib>
#include <algorithm>
#include <sstream>
#include <ctime>
#include <iostream>
#include "FileUploader.hpp"
#include "HttpRequest.hpp"
#include "StringUtils.hpp"

class HttpParser
{
private:
  std::string buffer;
  FileUploader uploader;

  void parseRequestLine(HttpRequest &request);

  void parseHeaders(HttpRequest &request);

  void handleHeaderEnd(HttpRequest &request);

  void parseBody(HttpRequest &request);

  bool processChunkSize(HttpRequest &request);

  bool processChunkData(HttpRequest &request);

  void parseLengthBody(HttpRequest &request);

  void parseChunkedBody(HttpRequest &request);

  void parseMultipartBody(HttpRequest &request);

  void parseBoundary(HttpRequest &request); // this  for  extracting the file name  from the body  on case  of  sending form data

  void parseMultipartFileData(HttpRequest &request);

public:
  HttpParser();
  ~HttpParser();

  void feed(const std::vector<char> &data);
  void parse(HttpRequest &request);
  void prepareBodyDestination(HttpRequest &request, const std::string &rootPath);

  FileUploader &getUploader();
};
