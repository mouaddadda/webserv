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

#include <exception>


class LocationConfig
{

public:
    std::string location_type;
    std::vector<std::string> allow_methods;
    std::string root;
    std::string index;
    bool autoindex;
    long client_max_body_size;
    // bool autoindex_set; // maybe use it to check if defined of no
    std::string cgi_pass;
    std::map<std::string, std::string> returns;

    LocationConfig create_location_object();
};

