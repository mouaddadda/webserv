#pragma once

#include <string>
#include <map>
#include <vector>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>



#include <cctype>
#include <cstdlib>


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

