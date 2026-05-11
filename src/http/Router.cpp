#include "Router.hpp"

Router::Router() {}

Router::~Router()
{
}

bool Router::isMethodAllowed(const std::string &method, const LocationConfig &loc)
{
    std::vector<std::string> methods = loc.getAllowMethods();
    std::vector<std::string>::const_iterator mtd;

    for (mtd = methods.begin(); mtd != methods.end(); mtd++)
    {
        if (method == *mtd)
            return true;
    }
    return false;
}

std::vector<LocationConfig>::const_iterator Router::findLongestMatchLocation(
    const std::string &url_path,
    const std::vector<LocationConfig> &locations)
{
    std::vector<LocationConfig>::const_iterator it;
    std::string longest_match = "";
    std::vector<LocationConfig>::const_iterator win_location = locations.end(); // default to end() if no match found

    std::cout << "[Router] matching location for path: " << url_path << std::endl;
    for (it = locations.begin(); it != locations.end(); it++)
    {
        const std::string &loc_path = it->getLocationType();
        bool is_match = false;

        std::cout << "[Router] checking location vectors: " << loc_path << std::endl;

        if (loc_path.empty())
            continue;

        if (loc_path == "/")
            is_match = true;
        else if (url_path.size() >= loc_path.size() && url_path.compare(0, loc_path.size(), loc_path) == 0) // /upload/text.txt
        {
            if (url_path.size() == loc_path.size() || url_path[loc_path.size()] == '/') // path /upload2
                is_match = true;
        }
        std::cout << "[Router]  prefix match: " << (is_match ? "yes" : "no") << std::endl;
        if (is_match && loc_path.size() > longest_match.size())
        {
            longest_match = loc_path;
            win_location = it;
            std::cout << "[Router]   new longest match: " << longest_match << std::endl;
        }
    }
    return win_location;
}

void Router::resolvePathType(const std::string &full_path, const std::string &effective_index,
                             const LocationConfig &location, const ServerConfig &server, Client &client)
{
    if (!location.getCgiPass().empty())
    {
        std::cout << "[Router] no CGI pass configured for this location" << std::endl;
        if (isCgiRequest(full_path, location, client))
            return;
        else {
            resolveCustomErrorPage(server, 403); // 403 Forbidden, Extension not found in CGI map
            return;
        }
    }

    if (fileExists(full_path))
    {
        std::cout << "[Router] path is a regular file" << std::endl;
        if (access(full_path.c_str(), R_OK) == 0)
        {
            this->statusCode = 200;
            setPhysicalPath(full_path);
            std::cout << "[Router] file is readable -> serve file" << std::endl;
        }
        else
        {
            std::cout << "[Router] file exists but not readable -> 403" << std::endl;
            resolveCustomErrorPage(server, 403);
        }
    }
    else if (isDirectory(full_path))
    {
        std::cout << "[Router] path is a directory" << std::endl;
        std::string dir_path = full_path;
        if (dir_path[dir_path.length() - 1] != '/')
            dir_path += '/';
        std::string index_path = dir_path + effective_index;
        std::cout << "[Router] try directory index: " << index_path << std::endl;
        if (fileExists(index_path))
        {
            this->statusCode = 200;
            setPhysicalPath(index_path);
            std::cout << "[Router] directory index found -> serve index" << std::endl;
        }
        else
        {
            std::cout << "[Router] directory index missing" << std::endl;
            if (location.getAutoindex())
            {
                this->statusCode = 200;
                setPhysicalPath(dir_path);
                std::cout << "[Router] autoindex enabled -> generate listing" << std::endl;
            }
            else
            {
                std::cout << "[Router] autoindex disabled -> 403" << std::endl;
                resolveCustomErrorPage(server, 403);
            }
        }
    }
    else
    {
        std::cout << "[Router] path is neither file nor directory -> 404" << std::endl;
        resolveCustomErrorPage(server, 404);
    }
}

// added this
static std::string extract_ext(std::string cgiFile)
{
    std::string extention;

    std::string::size_type pos = cgiFile.find(".");
    if (pos != std::string::npos)
    {
        extention = cgiFile.substr(pos);
    }
    return extention;
}

// i guess is  here
bool Router::isCgiRequest(const std::string &path, const LocationConfig &location, Client &client)
{
    std::string ext = extract_ext(path);

    const std::map<std::string, std::string> &cgi_pass = location.getCgiPass();
    if (cgi_pass.empty())
        return false;

    std::map<std::string, std::string>::const_iterator it = cgi_pass.find(ext);

    if (it != cgi_pass.end())
    {
        this->statusCode = 200;
        setPhysicalPath(path);
        client.setIsCgi(true);
        client.setCgiPath(it->second);

        return true;
    }
    return false;
}

void Router::resolveRoute(const HttpRequest &request, const ServerConfig &server, Client &client)
{

    std::cout << "\n\n[Router] request method: " << request.getMethod() << std::endl;
    std::cout << "[Router] request path  : " << request.getPath() << std::endl;

    std::vector<LocationConfig> locations = server.getLocations();
    if (locations.empty())
    {
        std::cout << "[Router] no locations in server config -> stop" << std::endl;
        return;
    }

    std::string url_path = request.getPath();
    // mouad alwa lbrowser dima kayzid "/" f l'url ila ma kaynach, hadchi 3lash kanb9aw n3awdou n7aydouha
    // if (url_path.empty())
    //     url_path = "/";
    // else if (url_path[0] != '/')
    //     url_path = "/" + url_path;

    std::vector<LocationConfig>::const_iterator win_location = findLongestMatchLocation(url_path, locations);
    if (win_location == locations.end())
    {
        std::cout << "[Router] no matching location found -> 404" << std::endl;
        resolveCustomErrorPage(server, 404);
        return;
    }

    this->rootPath = win_location->getRoot() + "/";

    std::string longest_match = win_location->getLocationType();
    std::cout << "[Router] selected location: " << longest_match << std::endl;


    // this is best place to check if it's a redirect or cgi request, because if we wait until resolvePathType, we might have already changed the physicalPath to something else and lost the original path info needed for CGI or redirect logic
    if (!win_location->getReturns().empty()) // if there is a return directive, we assume it's a redirect for now (since we don't have other types of returns yet)
    {
        this->statusCode = win_location->getReturns().begin()->first; // assuming only one return directive for redirect
        this->redirectUrl = win_location->getReturns().begin()->second;
        std::cout << "[Router] redirect directive found -> " << this->statusCode << " to " << this->redirectUrl << std::endl;
        return;
    }

    // if (longest_match == "/cgi")
    // {
    //     client.setIsCgi(true);
    //     std::cout << "[Router] CGI location matched, will check CGI pass later" << std::endl;
    // }

    std::string relative = url_path.substr(longest_match.length());
    std::string full_path;

    if (relative.empty())
    {
        if (win_location->getAutoindex())
            full_path = win_location->getRoot() + "/" + win_location->getIndex();
        else
            full_path = win_location->getRoot();
    }
    else
    {
        if (relative[0] != '/')
            relative = "/" + relative;
        full_path = win_location->getRoot() + relative;
    }

    std::cout << "[Router] longest_match: " << longest_match << std::endl;
    std::cout << "[Router] relative path: " << relative << std::endl;
    std::cout << "[Router] physical path candidate: " << full_path << std::endl;

    std::string effective_index = win_location->getIndex();
    if (effective_index.empty())
        effective_index = server.getIndex();

    bool method_allowed = isMethodAllowed(request.getMethod(), *win_location);

    // std::string cgi_path = win_location->getCgiPass();

    std::cout << "[Router] method allowed: " << (method_allowed ? "yes" : "no") << std::endl;

    if (method_allowed)
    {
        resolvePathType(full_path, effective_index, *win_location, server, client);
    }
    else
    {
        std::cout << "[Router] method not allowed -> 405" << std::endl;
        resolveCustomErrorPage(server, 405);
    }

    std::cout << "[Router] result statusCode: " << this->statusCode << std::endl;
    std::cout << "[Router] result physicalPath: " << this->physicalPath << std::endl;
    std::cout << "[Router] ---- resolveRoute end ----\n\n"
              << std::endl;
}

// Getters for Track B to consume
const std::string &Router::getPhysicalPath() const
{
    return physicalPath;
}
int Router::getStatusCode() const
{
    return statusCode;
}
const std::string &Router::getRedirectUrl() const
{
    return redirectUrl;
}

const std::string &Router::getrootPath() const
{
    return rootPath;
}

bool Router::isDirectory(const std::string &path) const
{
    struct stat file_info;
    if (stat(path.c_str(), &file_info) == 0)
    {
        if (S_ISDIR(file_info.st_mode))
            return true;
    }
    return false;
}
bool Router::fileExists(const std::string &path) const
{
    struct stat file_info;
    if (stat(path.c_str(), &file_info) == 0)
    {
        if (S_ISREG(file_info.st_mode))
            return true;
    }
    return false;
}

void Router::resolveCustomErrorPage(const ServerConfig &server, int code)
{
    std::string customPage = server.getCustomErrorPage(code);
    this->statusCode = code;

    setPhysicalPath(customPage);
}


void Router::setPhysicalPath(const std::string &path)
{
    this->physicalPath = path;
}
