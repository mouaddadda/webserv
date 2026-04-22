#pragma once

#include <string>
#include <map>
#include <vector>

class LocationConfig
{

public:
    std::vector<std::string> allow_methods;
    std::string root;
    std::string index;
    bool autoindex;
    std::string cgi_pass;
    std::map<std::string, std::string> returns;
};

