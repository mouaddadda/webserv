#pragma once

#include "LocationConfig.hpp"


class ServerConfig {
private:
    std::vector<long>  listen;
    std::vector<std::string> server_name;
    std::string root;
    std::string index;
    long client_max_body_size;
    std::map<long, std::string> error_page;
    bool autoindex;
    std::vector<LocationConfig> locations;

public:
    ServerConfig();
    
    //getters 
    std::vector<long> getListen() const;
    std::vector<std::string> &getServerNames();
    const std::vector<std::string> &getServerNames() const;
    const std::string &getRoot() const;
    const std::string &getIndex() const;
    long getClientMaxBodySize() const ;
    std::map<long, std::string> &getErrorPages();
    const std::map<long, std::string> &getErrorPages() const;
    bool getAutoindex() const;
    std::vector<LocationConfig> &getLocations();
    const std::vector<LocationConfig> &getLocations() const;
    std::string getCustomErrorPage(int statusCode) const;

    // setters
    void setListen(long value);
    void addServerName(const std::string &name);
    void setRoot(const std::string &value);
    void setIndex(const std::string &value);
    void setClientMaxBodySize(long value);
    void setErrorPage(long statusCode, const std::string &path);
    void setAutoindex(bool value);
    void addLocation(const LocationConfig &location);
};

class Server {
private:
    std::vector<ServerConfig> servers;

public:
    std::vector<ServerConfig> &getServers() { return servers; }
    const std::vector<ServerConfig> &getServers() const { return servers; }
    void addServer(const ServerConfig &serverConfig) { servers.push_back(serverConfig); }


    void parse_config(std::string configContent);
    void print_servers() const;


};
