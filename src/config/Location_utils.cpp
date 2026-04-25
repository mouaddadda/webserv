#include "LocationConfig.hpp"

LocationConfig::LocationConfig() : location_type(""),
root("./www/html"), index("index.html"), client_max_body_size(0)
{
    allow_methods.push_back("GET"); 
}

const std::string &LocationConfig::getLocationType() const {
     return location_type; 
}

void LocationConfig::setLocationType(const std::string &value) { 
    location_type = value; 
}
std::vector<std::string> &LocationConfig::getAllowMethods() { 
    return allow_methods; 
}
const std::vector<std::string> &LocationConfig::getAllowMethods() const { 
    return allow_methods; 
}
void LocationConfig::addAllowMethod(const std::string &method) { 
    allow_methods.push_back(method); 
}
const std::string &LocationConfig::getRoot() const { 
    return root; 
}
void LocationConfig::setRoot(const std::string &value) { 
    root = value; 
}
const std::string &LocationConfig::getIndex() const { 
    return index; 
}
void LocationConfig::setIndex(const std::string &value) { 
    index = value; 
}
bool LocationConfig::getAutoindex() const { 
    return autoindex; 
}
void LocationConfig::setAutoindex(bool value) { 
    autoindex = value; 
}
long LocationConfig::getClientMaxBodySize() const { 
    return client_max_body_size; 
}
void LocationConfig::setClientMaxBodySize(long value) { 
    client_max_body_size = value; 
}
std::vector<std::string> &LocationConfig::getCgiPass() { 
    return cgi_pass; 
}
const std::vector<std::string> &LocationConfig::getCgiPass() const { 
    return cgi_pass; 
}
void LocationConfig::addCgiPass(const std::string &value) { 
    cgi_pass.push_back(value); 
}
std::map<long, std::string> &LocationConfig::getReturns() { 
    return returns; 
}
const std::map<long, std::string> &LocationConfig::getReturns() const { 
    return returns; 
}
void LocationConfig::setReturn(long statusCode, const std::string &target) { 
    returns[statusCode] = target; 
}