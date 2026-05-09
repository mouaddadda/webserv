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

  // this  ones  to  handel  if the request  have  content length
  size_t contentLength; //  here we save  the  header  content  lenght number that  its promis
  size_t bytesReceived; // here we  check  how many  bytes  we  have  resev  so when we  have  the  complete  data as  we  promis fron the content  length  then we stop  saving

  // this ones  to handel the size  and if  we  shold wait for the  hexa  to come
  size_t currentChunkSize;  // the chunks  start  with a  hex that  represent the size  of the coming cunk
  bool waitingForChunkSize; // we  make this  true  to check if  we  have a  comign hex  chunks

  // this  ones  to  handel  if the  request  chunks have  boundarys
  bool hasBoundary;
  std::string boundary; // here  we  store  the bondary text from the header
  bool parsingFileBody; // this  is  to know  if  we  have  extract  the  file name  from the  request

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
