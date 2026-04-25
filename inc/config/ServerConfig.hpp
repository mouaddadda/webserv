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
    std::vector<ServerConfig> servers; // lets say i have 2 server, 2 object of ServerConfig, each object of ServerConfig has 2 object of LocationConfig, so i have 4 object of LocationConfig in total.
    ServerConfig create_default_values();
    // getServerCount();
    // printServerDetails(index);
    void parse_config(std::string configContent);
    void print_servers() const;
};


// parse_port(directive_value) → convert to int and set listen
// {
//     std::stringstream ss(directive_value);
//     long nmber;
//     ss >> nmber;
//     client_max_body_size = nmber * 1024 * 1024; // convert to bytes
// }
    

// sets_default_values() {
//     listen = 80;
//     server_name = "localhost";
//     root = "./www/html";
//     index = "index.html";
//     client_max_body_size = "1M";
// }
