#include "LocationConfig.hpp"
#include "ServerConfig.hpp"

LocationConfig::LocationConfig() : location_type(""),
                                   root(""),
                                   index(""),
                                   autoindex(false),
                                   has_autoindex(false),
                                   client_max_body_size(0),
                                   has_client_max_body_size(false)
{
    
}

const std::string &LocationConfig::getLocationType() const
{
    return location_type;
}

void LocationConfig::setLocationType(const std::string &value)
{
    location_type = value;
}

std::vector<std::string> &LocationConfig::getAllowMethods()
{
    return allow_methods;
}

const std::vector<std::string> &LocationConfig::getAllowMethods() const
{
    return allow_methods;
}

void LocationConfig::addAllowMethod(const std::string &method)
{
    allow_methods.push_back(method);
}

const std::string &LocationConfig::getRoot() const
{
    return root;
}

void LocationConfig::setRoot(const std::string &value)
{
    root = value;
}

const std::string &LocationConfig::getIndex() const
{
    return index;
}

void LocationConfig::setIndex(const std::string &value)
{
    index = value;
}

bool LocationConfig::getAutoindex() const
{
    return autoindex;
}

void LocationConfig::setAutoindex(bool value)
{
    autoindex = value;
    has_autoindex = true;
}

long LocationConfig::getClientMaxBodySize() const
{
    return client_max_body_size;
}

void LocationConfig::setClientMaxBodySize(long value)
{
    client_max_body_size = value;
    has_client_max_body_size = true;
}

std::map<std::string, std::string> &LocationConfig::getCgiPass()
{
    return cgi_pass;
}

const std::map<std::string, std::string> &LocationConfig::getCgiPass() const
{
    return cgi_pass;
}

void LocationConfig::addCgiPass(const std::string &ext, const std::string &path)
{
    cgi_pass[ext] = path;
}

std::map<long, std::string> &LocationConfig::getReturns()
{
    return returns;
}

const std::map<long, std::string> &LocationConfig::getReturns() const
{
    return returns;
}

void LocationConfig::setReturn(long statusCode, const std::string &target)
{
    returns[statusCode] = target;
}

void LocationConfig::applyServerDefaults(const ServerConfig &server)
{
    if (root.empty())
        root = server.getRoot();
    if (index.empty())
        index = server.getIndex();
    if (!has_autoindex)
        autoindex = server.getAutoindex();
    if (!has_client_max_body_size)
        client_max_body_size = server.getClientMaxBodySize();
}