#include "ResponseBuilder.hpp"

void ResponseBuilder::generateResponse(Client &client, const ServerConfig &serverCfg, SessionManager &sessionManager)
{
  HttpRequest &req = client.getRequest();
  HttpResponse &res = client.getResponse();

  if (!req.isKeepAlive())
    res.setHeader("Connection", "close");
  else
    res.setHeader("Connection", "keep-alive");

  std::string sessionId = req.getCookie("session_id");

  if (sessionId.empty() || !sessionManager.hasSession(sessionId))
  {
    sessionId = sessionManager.createSession();
    res.addCookie("session_id=" + sessionId + "; Path=/; Max-Age=3600");
  }

  std::string clientTheme = req.getCookie("theme");
  if (!clientTheme.empty())
    sessionManager.setTheme(sessionId, clientTheme);

  res.addCookie("theme=" + sessionManager.getTheme(sessionId) + "; Path=/; Max-Age=3600");

  if (req.getRouteStatusCode() >= 300 && req.getRouteStatusCode() < 400)
  {
    res.setStatusCode(req.getRouteStatusCode());
    res.setHeader("Location", req.getRedirectUrl());
    res.setHeader("Content-Length", "0");

    return res.buildResponseBuffer();
  }

  if (req.getState() == ERROR_STATE || req.getRouteStatusCode() >= 400)
    return buildErrorResponse(req.getRouteStatusCode(), res, serverCfg);

  if (client.getIsCgi())
  {
    CgiHandler cgi;
    std::string script_path = req.getRoutedPath();

    try
    {
      cgi.handleCgiRequest(req, client, script_path);

      client.setCgiReadFd(cgi.getReadFd());
      client.setCgiPid(cgi.getPid());

      return;
    }
    catch (const CGIException &e)
    {
      std::cout << "CGI Error: " << e.what() << std::endl;
      if (e.getCode() == CGI_TIMEOUT)
        return buildErrorResponse(504, res, serverCfg);
      else if (e.getCode() == CGI_INVALID_OUTPUT)
        return buildErrorResponse(404, res, serverCfg);
      else
        return buildErrorResponse(500, res, serverCfg);
    }
  }

  if (req.getMethod() == "POST")
  {
    res.setStatusCode(201);
    res.setHeader("Content-Type", "text/plain");
    res.setBody("Upload successful.");
    return res.buildResponseBuffer();
  }

  if (req.getMethod() == "DELETE")
    return buildDeleteResponse(req.getRoutedPath(), res, serverCfg);

  // DEFAULT HANDEL  GET
  std::string path = req.getRoutedPath();

  if (!path.empty() && path[path.length() - 1] == '/')
    return buildAutoIndexResponse(path, req.getPath(), res, serverCfg);
  else
    return buildStaticFileResponse(path, res, serverCfg);
}

void ResponseBuilder::buildStaticFileResponse(const std::string &path, HttpResponse &response, const ServerConfig &serverCfg)
{
  struct stat stat_buf;
  if (stat(path.c_str(), &stat_buf) == -1)
    return buildErrorResponse(404, response, serverCfg); // File doesn't exist or not found

  if (!response.openFileStream(path))
    return buildErrorResponse(403, response, serverCfg); // File exists, but permission denied!

  response.setStatusCode(200);
  response.setHeader("Content-Type", getMimeType(path));

  std::ostringstream lengthStr;
  lengthStr << stat_buf.st_size;
  response.setHeader("Content-Length", lengthStr.str());

  response.buildResponseBuffer();
}

void ResponseBuilder::buildDeleteResponse(const std::string &path, HttpResponse &response, const ServerConfig &serverCfg)
{
  if (std::remove(path.c_str()) == 0)
  {
    response.setStatusCode(204); // 204 No Content (Successful delete)
    response.buildResponseBuffer();
  }
  else
    return buildErrorResponse(403, response, serverCfg); // 403 Forbidden (Can't delete)
}

void ResponseBuilder::buildErrorResponse(int statusCode, HttpResponse &response, const ServerConfig &serverCfg)
{
  response.setStatusCode(statusCode);

  // If the request parser found an error that requires closing, ensure the header is there
  response.setHeader("Connection", "close");

  const std::map<long, std::string> &errorPages = serverCfg.getErrorPages();
  std::map<long, std::string>::const_iterator it = errorPages.find(statusCode);

  if (it != errorPages.end())
  {
    std::string customPagePath = it->second;
    struct stat stat_buf;

    if (stat(customPagePath.c_str(), &stat_buf) == 0 && S_ISREG(stat_buf.st_mode))
    {
      if (response.openFileStream(customPagePath))
      {
        response.setHeader("Content-Type", getMimeType(customPagePath));

        std::ostringstream lengthStr;
        lengthStr << stat_buf.st_size;
        response.setHeader("Content-Length", lengthStr.str());
        return response.buildResponseBuffer();
      }
    }
  }
  response.setHeader("Content-Type", "text/html");
  std::string htmlBody = ErrorPageGenerator::generateDefaultPage(statusCode, response.getDefaultStatusMessage(statusCode));
  response.setBody(htmlBody);
  response.buildResponseBuffer();
}

std::string ResponseBuilder::getMimeType(const std::string &path)
{
  size_t dotPos = path.find_last_of('.');
  if (dotPos == std::string::npos)
    return "application/octet-stream";

  std::string ext = path.substr(dotPos);
  if (ext == ".html" || ext == ".htm")
    return "text/html";
  if (ext == ".css")
    return "text/css";
  if (ext == ".js")
    return "application/javascript";
  if (ext == ".png")
    return "image/png";
  if (ext == ".jpg" || ext == ".jpeg")
    return "image/jpeg";
  if (ext == ".gif")
    return "image/gif";
  if (ext == ".mp4")
    return "video/mp4";

  return "application/octet-stream";
}

void ResponseBuilder::buildAutoIndexResponse(const std::string &physicalPath, const std::string &requestPath, HttpResponse &response, const ServerConfig &serverCfg)
{
  std::string htmlBody = AutoIndexGenerator::generate(physicalPath, requestPath);

  if (htmlBody.empty())
    return buildErrorResponse(403, response, serverCfg);

  // 2. Format the HTTP Response
  response.setStatusCode(200);
  response.setHeader("Content-Type", "text/html");

  std::ostringstream lengthStr;
  lengthStr << htmlBody.length();
  response.setHeader("Content-Length", lengthStr.str());

  response.setBody(htmlBody);
  response.buildResponseBuffer();
}
