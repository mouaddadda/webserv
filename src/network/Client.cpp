#include "Client.hpp"
#include "Router.hpp"

Client::Client() : fd(-1), lastActiveTime(std::time(NULL)), isCgi(false), cgiReadFd(-1), cgiPid(-1)
{
}

Client::Client(int fd, int serverListenFd) : fd(fd), lastActiveTime(std::time(NULL)), serverListenFd(serverListenFd), isCgi(false), cgiReadFd(-1), cgiPid(-1)
{
}

Client::~Client()
{
}

int Client::getFd() const
{
  return fd;
}

time_t Client::getLastActiveTime() const
{
  return lastActiveTime;
}

void Client::updateLastActiveTime()
{
  lastActiveTime = time(NULL);
}

HttpParser &Client::getParser()
{
  return parser;
}

HttpRequest &Client::getRequest()
{
  return request;
}

int Client::getServerListenFd() const
{
  return serverListenFd;
}

bool Client::getIsCgi() const
{
  return isCgi;
}

void Client::setIsCgi(bool isCgi)
{
  this->isCgi = isCgi;
}

const std::string &Client::getCgiPath() const
{
  return cgiPath;
}

void Client::setCgiPath(const std::string &path)
{
  cgiPath = path;
}

HttpResponse &Client::getResponse()
{
  return response;
}

int Client::getCgiReadFd() const
{
  return cgiReadFd;
}

void Client::setCgiReadFd(int fd)
{
  cgiReadFd = fd;
}

pid_t Client::getCgiPid() const
{
  return cgiPid;
}

void Client::setCgiPid(pid_t pid)
{
  cgiPid = pid;
}

std::string &Client::getCgiBuffer()
{
  return cgi_output;
}

int Client::getCgiWriteFd() const
{
  return cgiWriteFd;
}

void Client::setCgiWriteFd(int fd)
{
  cgiWriteFd = fd;
}

void Client::clearCgi()
{
  if (cgiPid > 0)
  {
    kill(cgiPid, SIGKILL);
    waitpid(cgiPid, NULL, 0);
  }

  if (cgiReadFd != -1)
  {
    close(cgiReadFd);
  }
  if (cgiWriteFd != -1)
  {
    close(cgiWriteFd);
  }

  cgiPid = -1;
  cgiReadFd = -1;
  cgiWriteFd = -1;
  isCgi = false;
}

bool Client::readRequestData()
{
  char buffer[SOCKET_READ_BUFFER_SIZE];

  int readedBytes = recv(fd, buffer, sizeof(buffer), 0);

  if (readedBytes == 0)
  {
    std::cout << "Client on FD " << fd << " disconnected gracefully.\n";
    return (false);
  }
  else if (readedBytes < 0)
  {
    std::cerr << "Error : receiving network data from FD " << fd << std::endl;
    return (false);
  }

  updateLastActiveTime();

  std::vector<char> data(buffer, buffer + readedBytes);

  parser.feed(data);

  return (true);
}

void Client::processRequestData(ServerConfig &serverCfg)
{
  Router router;

  router.resolveRoute(request, serverCfg, *this);

  request.setRouteStatusCode(router.getStatusCode());
  request.setRoutedPath(router.getPhysicalPath());
  request.setRedirectUrl(router.getRedirectUrl());

  if (request.getRouteStatusCode() >= 300 && request.getRouteStatusCode() < 400) // on case  its  a  redirect  ignore  everythign  and redirect
    return request.setState(COMPLETE);

  if (request.getRouteStatusCode() >= 400)
    return request.setState(ERROR_STATE);

  long maxBodySize = serverCfg.getClientMaxBodySize();
  request.setMaxBodySize(maxBodySize);

  if (maxBodySize > 0 && request.getTracker().getContentLength() > static_cast<size_t>(maxBodySize))
  {
    request.setHeader("Connection", "close");
    request.setState(ERROR_STATE);
    return request.setRouteStatusCode(413);
  }

  if (request.getMethod() == "POST")
  {
    parser.prepareBodyDestination(request, router.getrootPath());
    request.setState(BODY);
  }
  else
    request.setState(COMPLETE);
}

bool Client::sendResponseData()
{
  if (response.getResponseBuffer().empty() && response.isFileStreamOpen())
  {
    char tempBuffer[SOCKET_SEND_BUFFER_SIZE];
    std::ifstream &stream = response.getFileStream();

    stream.read(tempBuffer, sizeof(tempBuffer));
    std::streamsize bytesRead = stream.gcount();

    if (bytesRead > 0)
      response.appendToBuffer(tempBuffer, static_cast<size_t>(bytesRead));

    if (stream.eof() || bytesRead == 0)
      response.closeFileStream();
  }

  const std::vector<char> &buffer = response.getResponseBuffer();

  if (!buffer.empty())
  {
    int sent = send(fd, buffer.data(), buffer.size(), 0);

    if (sent > 0)
    {
      response.eraseFromBuffer(sent);
      response.addBytesSent(sent);
      updateLastActiveTime();
      return true;
    }
    else
    {
      return false;
    }
  }

  return true;
}
