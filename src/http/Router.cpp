#include "Router.hpp"

Router::Router() {}

Router::~Router()
{
}
// Checks whether the HTTP method is allowed by the location config.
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
// Finds the longest matching location prefix for the requested URL path.
std::vector<LocationConfig>::const_iterator Router::findLongestMatchLocation(
    const std::string &url_path,
    const std::vector<LocationConfig> &locations)
{
    std::vector<LocationConfig>::const_iterator it;
    std::string longest_match = "";
    std::vector<LocationConfig>::const_iterator win_location = locations.end(); // default to end() if no match found

    // [Router] matching location for path:
    for (it = locations.begin(); it != locations.end(); it++)
    {
        const std::string &loc_path = it->getLocationType();
        bool is_match = false;

        if (loc_path.empty())
            continue;

        if (loc_path == "/")
            is_match = true;
        else if (url_path.size() >= loc_path.size() && url_path.compare(0, loc_path.size(), loc_path) == 0)
        {
            if (url_path.size() == loc_path.size() || url_path[loc_path.size()] == '/')
                is_match = true;
        }
        if (is_match && loc_path.size() > longest_match.size())
        {
            longest_match = loc_path;
            win_location = it;
            // [Router]   new longest match: longest_match
        }
    }
    return win_location;
}
// Resolves a path as a file, directory, autoindex, or error page.
void Router::resolvePathType(const std::string &full_path, const std::string &effective_index,
                             const LocationConfig &location, const ServerConfig &server, Client &client)
{
    if (fileExists(full_path))
    {
        // [Router] path is a regular file
        if (access(full_path.c_str(), R_OK) == 0)
        {
            this->statusCode = 200;
            setPhysicalPath(full_path);
        }
        else
        {
            // [Router] file exists but not readable
            resolveCustomErrorPage(server, 403);
        }
    }
    else if (isDirectory(full_path))
    {
        std::string dir_path = full_path;
        if (dir_path[dir_path.length() - 1] != '/')
            dir_path += '/';
        std::string index_path = dir_path + effective_index;
        if (fileExists(index_path))
        {
            this->statusCode = 200;
            setPhysicalPath(index_path);
            // [Router] directory index found -> serve index
        }
        else
        {
            // [Router] directory index missing
            if (location.getAutoindex())
            {
                this->statusCode = 200;
                setPhysicalPath(dir_path);
                // [Router] autoindex enabled -> generate listing
            }
            else
            {
                // [Router] autoindex disabled
                resolveCustomErrorPage(server, 404);
            }
        }
    }
    else
    {
        // [Router] path is neither file nor directory
        resolveCustomErrorPage(server, 404);
    }

    if (!location.getCgiPass().empty())
    {
        // [Router] CGI pass configured, checking extensions
        if (isCgiRequest(getPhysicalPath(), location, client)) {
            // [Router] CGI match found.
            return;
        }
    }
}
// Extracts the file extension from a CGI path.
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
// Checks whether the requested file matches a configured CGI extension.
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

// Resolves the request into a final route using server and location configuration.
void Router::resolveRoute(const HttpRequest &request, const ServerConfig &server, Client &client)
{
    std::vector<LocationConfig> locations = server.getLocations();
    if (locations.empty())
        return;

    std::string url_path = request.getPath();
    std::vector<LocationConfig>::const_iterator win_location = findLongestMatchLocation(url_path, locations);
    if (win_location == locations.end()) // no matching location found
    {
        resolveCustomErrorPage(server, 404);
        return;
    }

    this->rootPath = win_location->getRoot() + "/";
    std::string longest_match = win_location->getLocationType();
    this->locationBodySize = win_location->getClientMaxBodySize() > 0 ? win_location->getClientMaxBodySize() : server.getClientMaxBodySize();

    // this is best place to check if it's a redirect because if we wait we might have already changed the physicalPath
    if (!win_location->getReturns().empty())
    {
        this->statusCode = win_location->getReturns().begin()->first;
        this->redirectUrl = win_location->getReturns().begin()->second;
        return;
    }

    std::string relative = url_path.substr(longest_match.length());
    std::string full_path;

    if (request.getMethod() == "DELETE" || longest_match == "/delete")
        full_path = win_location->getRoot() + request.getPath();
    else if (relative.empty())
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

    std::string effective_index = win_location->getIndex();
    if (effective_index.empty())
        effective_index = server.getIndex();

    bool method_allowed = isMethodAllowed(request.getMethod(), *win_location);

    if (method_allowed)
        resolvePathType(full_path, effective_index, *win_location, server, client);
    else
        resolveCustomErrorPage(server, 405);
}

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
// Sets a custom error page path and status code.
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

long Router::getlocationBodySize() const {
    return this->locationBodySize;  
}
