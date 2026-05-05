#ifndef ROUTER_HPP
#define ROUTER_HPP

#include "HttpRequest.hpp"
#include "ServerConfig.hpp"
#include "LocationConfig.hpp"
#include <string>
#include <sys/stat.h> // Required for stat() to check file existence
#include <sstream>
#include <cctype>
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>
#include "Client.hpp"


class Router
{
private:
    std::string physicalPath;
    int statusCode;
    // std::string error_path;
    std::string redirectUrl; // Added to handle 301/302 redirects

    // Internal helper functions
    bool isMethodAllowed(const std::string &method, const LocationConfig &loc);
    bool isDirectory(const std::string &path) const;
    bool fileExists(const std::string &path) const;
    void resolveCustomErrorPage(const ServerConfig &server, int code);
    std::vector<LocationConfig>::const_iterator findLongestMatchLocation(
        const std::string &url_path,
        const std::vector<LocationConfig> &locations);
    void resolvePathType(
        const std::string &full_path,
        const std::string &effective_index,
        const LocationConfig &location,
        const ServerConfig &server);

public:
    Router();
    ~Router();

    // The main engine for Track A
    void resolveRoute(const HttpRequest &request, const ServerConfig &server, Client &client);

    // Getters for Track B to consume
    const std::string &getPhysicalPath() const;
    int getStatusCode() const;
    const std::string &getRedirectUrl() const;
    const std::string &getErrorPath() const;
    void setPhysicalPath(const std::string &path);
};

#endif
