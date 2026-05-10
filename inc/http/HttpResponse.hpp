#pragma once

#include <string>
#include <map>
#include <vector>
#include <sstream>
#include <iostream>
#include <unistd.h>
#include <fstream>

class HttpResponse
{
private:
  int statusCode;
  std::string statusMessage;
  std::map<std::string, std::string> headers;
  std::vector<char> responseBuffer;
  std::ifstream fileStream;

  size_t bytesSent;
  size_t totalBytesToSend;
  bool isReady;

  std::string getDefaultStatusMessage(int code) const;

public:
  HttpResponse();
  ~HttpResponse();
  HttpResponse(const HttpResponse &other);
  HttpResponse &operator=(const HttpResponse &other);

  void clear();

  // Getters
  int getStatusCode() const;
  bool getIsReady() const;
  size_t getBytesSent() const;
  size_t getTotalBytesToSend() const;
  const std::vector<char> &getResponseBuffer() const;
  bool isComplete() const;
  bool openFileStream(const std::string &path);
  std::ifstream &getFileStream();

  // Setters
  void setStatusCode(int code);
  void setHeader(const std::string &key, const std::string &value);
  void setBody(const std::string &bodyStr);
  void setBody(const std::vector<char> &bodyData);
  void setIsReady(bool ready);
  void addBytesSent(size_t bytes);

  bool isFileStreamOpen() const;
  void closeFileStream();
  void buildResponseBuffer();
  void appendToBuffer(const char *data, size_t length);
  void eraseFromBuffer(size_t length);
};
