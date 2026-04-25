#include "LocationConfig.hpp"

void parse_allow_methods(std::string valueStr, LocationConfig &locationObj) {

    std::stringstream ss(valueStr);
    std::string address;

    while (ss >> address)
    {
        locationObj.allow_methods.push_back(address);
    }

}

void parse_cgi(std::string valueStr, LocationConfig &locationObj) {

    std::stringstream ss(valueStr);
    std::string execut;

    while (ss >> execut)
    {
        locationObj.cgi_pass.push_back(execut);
    }

    
    //PrintVec(SrvConfig.server_name);
}

LocationConfig LocationConfig::create_location_object() {
    LocationConfig locationCfg;  
    locationCfg.location_type = "";
    locationCfg.allow_methods.push_back("GET");
    locationCfg.root = "./www/html";
    locationCfg.index = "index.html";
    locationCfg.autoindex = false;
    locationCfg.client_max_body_size = 1*1024*1024;
    // locationCfg.cgi_pass = "";

    // std::map<std::string, std::string> returns;
    return locationCfg;
}

