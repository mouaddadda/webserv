#pragma once

#include <string>
#include <map>
#include <vector>
#include <sstream>
#include <iostream>

class HttpResponse
{
private:
  int statusCode;
  std::string statusMessage;
  std::map<std::string, std::string> headers;
  std::vector<char> responseBuffer;

  size_t bytesSent;
  size_t totalBytesToSend;
  bool isReady;

  std::string getDefaultStatusMessage(int code) const;

public:
  HttpResponse();
  ~HttpResponse();

  void clear();

  // Getters
  int getStatusCode() const;
  bool getIsReady() const;
  size_t getBytesSent() const;
  size_t getTotalBytesToSend() const;
  const std::vector<char> &getResponseBuffer() const;
  bool isComplete() const;

  // Setters
  void setStatusCode(int code);
  void setHeader(const std::string &key, const std::string &value);
  void setBody(const std::string &bodyStr);
  void setBody(const std::vector<char> &bodyData);
  void setIsReady(bool ready);
  void addBytesSent(size_t bytes);

  void buildResponseBuffer();
};
