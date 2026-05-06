#pragma once

#include <string>
#include <map>
#include <vector>
#include <iostream>
#include <fstream>
#include <sstream>
#include <cctype>
#include <cstdlib>
#include <exception>
#include <stdexcept>


class ServerConfig;


class LocationConfig
{
private:
    std::string location_type;
    std::vector<std::string> allow_methods;
    std::string root;
    std::string index;
    bool autoindex;
    bool has_autoindex;
    long client_max_body_size;
    bool has_client_max_body_size;
    std::map<std::string, std::string> cgi_pass;
    std::map<long, std::string> returns;

public:
    LocationConfig();

    // getters
    const std::string &getLocationType() const;
    std::vector<std::string> &getAllowMethods();
    const std::vector<std::string> &getAllowMethods() const;
    const std::string &getRoot() const;
    const std::string &getIndex() const;
    bool getAutoindex() const;
    long getClientMaxBodySize() const;
    std::map<std::string, std::string> &getCgiPass();
    const std::map<std::string, std::string> &getCgiPass() const;
    std::map<long, std::string> &getReturns();
    const std::map<long, std::string> &getReturns() const;

    // setters
    void setLocationType(const std::string &value);
    void addAllowMethod(const std::string &method);
    void setRoot(const std::string &value);
    void setIndex(const std::string &value);
    void setAutoindex(bool value);
    void setClientMaxBodySize(long value);
    void addCgiPass(const std::string &ext, const std::string &path);
    void setReturn(long statusCode, const std::string &target);
    void applyServerDefaults(const ServerConfig &server);

};

void parse_allow_methods(std::string valueStr, LocationConfig &locationObj);
void parse_cgi(std::string valueStr, LocationConfig &locationObj);
long converToInt(std::string valueStr);
void parse_returns(std::string valueStr, LocationConfig &locationObj);
int locationHeader_helper(std::string value, std::string directive, LocationConfig &locationObj);
int isValidLocationHeader(const std::string &line, ServerConfig &SrvConfig, std::ifstream &file);
std::string parse_key_value(std::string valueStr);
std::string trimLine(const std::string& str);
std::string trimComment(const std::string &line);
bool check_autoindex(std::string valueStr);
long set_body_size(std::string valueStr);
std::string normalizeUri(std::string  url_path);


