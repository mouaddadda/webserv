#pragma once

#include <string>
#include <cstddef>

enum BodyState
{
  NONE,
  LENGTH,
  CHUNKED
};

class BodyTracker
{
  BodyState Type;

  size_t contentLength;
  size_t bytesReceived;

  size_t currentChunkSize;
  bool waitingForChunkSize;

  bool hasBoundary;
  std::string boundary;
  bool parsingFileBody;

  bool complete;

public:
  BodyTracker();
  ~BodyTracker();

  // Getters
  BodyState getType() const;
  size_t getContentLength() const;
  size_t getBytesReceived() const;
  size_t getCurrentChunkSize() const;
  bool getWaitingForChunkSize() const;
  bool getHasBoundary() const;
  const std::string &getBoundary() const;
  bool getParsingFileBody() const;
  bool getComplete() const;

  // Setters
  void setType(BodyState type);
  void setContentLength(size_t length);
  void setBytesReceived(size_t bytes);
  void setCurrentChunkSize(size_t size);
  void setWaitingForChunkSize(bool waiting);
  void setHasBoundary(bool multipart);
  void setBoundary(const std::string &boundary);
  void setParsingFileBody(bool parsed);
  void setComplete(bool complete);
};
