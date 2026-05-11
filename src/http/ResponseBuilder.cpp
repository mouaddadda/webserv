#include "ResponseBuilder.hpp"

void ResponseBuilder::generateResponse(Client &client)
{
  HttpRequest &req = client.getRequest();
  HttpResponse &res = client.getResponse();

  if (req.getRouteStatusCode() >= 300 && req.getRouteStatusCode() < 400)
  {
    res.setStatusCode(req.getRouteStatusCode());
    res.setHeader("Location", req.getRedirectUrl());
    res.setHeader("Content-Length", "0");

    res.buildResponseBuffer();
    return;
  }

  if (req.getState() == ERROR_STATE || req.getRouteStatusCode() >= 400)
  {
    buildErrorResponse(req.getRouteStatusCode(), res);
  }

  if (client.getIsCgi())
  {
    // the cgi response  will be handled here
  }

  if (req.getMethod() == "POST")
  {
    res.setStatusCode(201);
    res.setHeader("Content-Type", "text/plain");
    res.setBody("Upload successful.");
    res.buildResponseBuffer();
    return;
  }

  if (req.getMethod() == "DELETE")
  {
    buildDeleteResponse(req.getRoutedPath(), res);
    return;
  }

  // DEFAULT HANDEL  GET

  std::string path = req.getRoutedPath();

  if (!path.empty() && path[path.length() - 1] == '/') // we check  if  its  autoindex
    buildAutoIndexResponse(path, req.getPath(), res);
  else
    buildStaticFileResponse(path, res);
}

void ResponseBuilder::buildStaticFileResponse(const std::string &path, HttpResponse &response)
{

  struct stat stat_buf;
  if (stat(path.c_str(), &stat_buf) == -1)
  {
    buildErrorResponse(404, response); // File doesn't exist or not found
    return;
  }

  if (!response.openFileStream(path))
  {
    buildErrorResponse(403, response); // File exists, but permission denied!
    return;
  }

  response.setStatusCode(200);
  response.setHeader("Content-Type", getMimeType(path));

  std::ostringstream lengthStr;
  lengthStr << stat_buf.st_size;
  response.setHeader("Content-Length", lengthStr.str());

  response.buildResponseBuffer();
}

void ResponseBuilder::buildDeleteResponse(const std::string &path, HttpResponse &response)
{
  if (std::remove(path.c_str()) == 0)
  {
    response.setStatusCode(204); // 204 No Content (Successful delete)
    response.buildResponseBuffer();
  }
  else
  {
    buildErrorResponse(403, response); // 403 Forbidden (Can't delete)
  }
}

void ResponseBuilder::buildErrorResponse(int statusCode, HttpResponse &response)
{
  response.setStatusCode(statusCode);
  response.setHeader("Content-Type", "text/plain");
  std::ostringstream html;

  html << "<html><body><center><h1>" << statusCode << " Error</h1></center></body></html>";

  response.setBody(html.str());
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

void ResponseBuilder::buildAutoIndexResponse(const std::string &physicalPath, const std::string &requestPath, HttpResponse &response)
{
  (void)physicalPath;
  (void)requestPath;

  response.setStatusCode(501);
  response.setHeader("Content-Type", "text/html");
  response.setBody("<html><body><h1>Auto-Index Not Implemented Yet</h1></body></html>");
  response.buildResponseBuffer();
}
