#pragma once

#include "LocationConfig.hpp"


class ServerConfig {
public:
    int listen;
    std::string server_name;
    std::string root;
    std::string index;
    std::string client_max_body_size;
    std::map<std::string, std::string> error_page;
    std::vector<LocationConfig> locations;

};

class Server {
public:
    std::vector<ServerConfig> servers; // lets say i have 2 server, 2 object of ServerConfig, each object of ServerConfig has 2 object of LocationConfig, so i have 4 object of LocationConfig in total.

};