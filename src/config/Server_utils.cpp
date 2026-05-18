#include "ServerConfig.hpp"

ServerConfig::ServerConfig() : listen(0),
                               root("www"),
                               index("index.html"),
                               client_max_body_size(0),
                               autoindex(false)
{
    server_name.push_back("localhost");
}

std::vector<long> ServerConfig::getListen() const
{
    return listen;
}

void ServerConfig::setListen(long value)
{
    listen.push_back(value);
}
std::vector<std::string> &ServerConfig::getServerNames()
{
    return server_name;
}
const std::vector<std::string> &ServerConfig::getServerNames() const
{
    return server_name;
}
void ServerConfig::addServerName(const std::string &name)
{
    server_name.push_back(name);
}
const std::string &ServerConfig::getRoot() const
{
    return root;
}
void ServerConfig::setRoot(const std::string &value)
{
    root = value;
}
const std::string &ServerConfig::getIndex() const
{
    return index;
}
void ServerConfig::setIndex(const std::string &value)
{
    index = value;
}
long ServerConfig::getClientMaxBodySize() const
{
    return client_max_body_size;
}
void ServerConfig::setClientMaxBodySize(long value)
{
    client_max_body_size = value;
}
std::map<long, std::string> &ServerConfig::getErrorPages()
{
    return error_page;
}
const std::map<long, std::string> &ServerConfig::getErrorPages() const
{
    return error_page;
}
void ServerConfig::setErrorPage(long statusCode, const std::string &path)
{
    error_page[statusCode] = path;
}
bool ServerConfig::getAutoindex() const
{
    return autoindex;
}
void ServerConfig::setAutoindex(bool value)
{
    autoindex = value;
}
std::vector<LocationConfig> &ServerConfig::getLocations()
{
    return locations;
}
const std::vector<LocationConfig> &ServerConfig::getLocations() const
{
    return locations;
}
void ServerConfig::addLocation(const LocationConfig &location)
{
    locations.push_back(location);
}