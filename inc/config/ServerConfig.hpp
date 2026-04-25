#pragma once

#include "LocationConfig.hpp"


class ServerConfig {
public:
    long listen;
    std::vector<std::string> server_name;
    std::string root;
    std::string index;
    long client_max_body_size;
    std::map<long, std::string> error_page;
    bool autoindex;
    std::vector<LocationConfig> locations;

    LocationConfig create_location_object();

};

class Server {
public:
    // size_t counter;
    std::vector<ServerConfig> servers; 
    ServerConfig create_default_values();
    // getServerCount();
    // printServerDetails(index);
    void parse_config(std::string configContent);
    void print_servers() const;
};
