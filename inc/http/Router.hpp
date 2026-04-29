#ifndef ROUTER_HPP
#define ROUTER_HPP

#include "HttpRequest.hpp"
#include "ServerConfig.hpp"
#include "LocationConfig.hpp"
#include <string>
#include <sys/stat.h> // Required for stat() to check file existence

class Router
{
private:
    std::string physicalPath;
    int         statusCode;
    std::string redirectUrl; // Added to handle 301/302 redirects

    // Internal helper functions
    bool isMethodAllowed(const std::string& method, const LocationConfig& loc) const;
    bool isDirectory(const std::string& path) const;
    bool fileExists(const std::string& path) const;
    void resolveCustomErrorPage(const ServerConfig& server, int code);

public:
    Router();
    Router(const Router& other);
    Router& operator=(const Router& other);
    ~Router();

    // The main engine for Track A
    void resolveRoute(const HttpRequest& request, const ServerConfig& server);

    // Getters for Track B to consume
    const std::string& getPhysicalPath() const;
    int getStatusCode() const;
    const std::string& getRedirectUrl() const;
};

#endif


// 👉 Longest prefix match
// Example:
// location / {}
// location /upload {}
// location /upload/images {}

// Request:    /upload/images/logo.png
// 👉 Match:   /upload/images

// Request:    /
// 👉 Match:   /

size = 1;
longest_match = '/'
std::string::size_type pos= 0;
while (locations ) {
    pos = URL.find("/", pos+1); // pos = 7
    std::string part_path = substr(0, pos); // (1) /upload  (2) /upload/images
    if (part_path == location[0] && longest_math.size() < part_path)
        longest_match = part_path;// (1) /upload
}



✅ Step 3: Build physical path
location /upload {
    root www/files;
}

Request:  /upload/file.txt
👉 Remove prefix: /file.txt
location.path = /upload

relative = uri.substr(location.path.length()); //    /file.txt
full_path = location.root + relative; //            www/files/file.txt