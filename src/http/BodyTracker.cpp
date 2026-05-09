#include "BodyTracker.hpp"

BodyTracker::BodyTracker() : Type(NONE), contentLength(0), bytesReceived(0), currentChunkSize(0), waitingForChunkSize(true), hasBoundary(false), parsingFileBody(false), complete(false)
{
}

BodyTracker::~BodyTracker()
{
}

// Getters

BodyState BodyTracker::getType() const
{
  return Type;
}

size_t BodyTracker::getContentLength() const
{
  return contentLength;
}

size_t BodyTracker::getBytesReceived() const
{
  return bytesReceived;
}

size_t BodyTracker::getCurrentChunkSize() const
{
  return currentChunkSize;
}

bool BodyTracker::getWaitingForChunkSize() const
{
  return waitingForChunkSize;
}

bool BodyTracker::getHasBoundary() const
{
  return hasBoundary;
}

const std::string &BodyTracker::getBoundary() const
{
  return boundary;
}

bool BodyTracker::getParsingFileBody() const
{
  return parsingFileBody;
}

bool BodyTracker::getComplete() const
{
  return complete;
}

// Setters

void BodyTracker::setType(BodyState type)
{
  Type = type;
}

void BodyTracker::setContentLength(size_t length)
{
  contentLength = length;
}

void BodyTracker::setBytesReceived(size_t bytes)
{
  bytesReceived = bytes;
}

void BodyTracker::setCurrentChunkSize(size_t size)
{
  currentChunkSize = size;
}

void BodyTracker::setWaitingForChunkSize(bool waiting)
{
  waitingForChunkSize = waiting;
}

void BodyTracker::setHasBoundary(bool multipart)
{
  hasBoundary = multipart;
}

void BodyTracker::setBoundary(const std::string &b)
{
  boundary = b;
}

void BodyTracker::setParsingFileBody(bool parsed)
{
  parsingFileBody = parsed;
}

void BodyTracker::setComplete(bool complete)
{
  this->complete = complete;
}
