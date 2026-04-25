#include "ServerConfig.hpp"

void PrintVec(std::vector<std::string> pairs) {
    std::vector<std::string>::const_iterator it;
    for (it = pairs.begin(); it != pairs.end(); ++it) {
        std::cout << "|" << *it << "|" << " ";
    }
    std::cout << std::endl;

}


size_t braces_counter = 0;


std::string trimLine(const std::string& str)
{
    std::size_t start = 0;
    std::size_t end = str.size();

    while (start < end && std::isspace((str[start]))) {
        ++start; 
    }
    while (end > start && std::isspace((str[end - 1]))) {
        --end;
    }
    return str.substr(start, end - start);
}

std::string trimComment(const std::string &line)
{
    std::string::size_type p = line.find('#');
    if (p == std::string::npos)
        return line;
    return line.substr(0, p);
}


// std::string parse_server_directive(const std::string serverLine) {
//     std::istringstream iss(line);
//     std::string directive;
//     iss >> directive;


// }

// "    listen 8080 442 1223;   # error"
// listen 8080 442 1223;   # error
//     server_name localhost 10024.45; # okay

//     root www/html;    
//     index index.html;

//     client_max_body_size 10;
    
//     error_page 404 www/html/404.html;    
//     error_page 404 ./errors/404.html;

long converToInt(std::string valueStr) {
    std::stringstream ss(valueStr);
    long port;
    char leftover;

    if (!(ss >> port) || (ss >> leftover))
        throw std::invalid_argument("Error: number is not Valid!");
    return port;
}

void parse_port(std::string valueStr, ServerConfig &SrvConfig)
{
    long port = converToInt(valueStr);
    if (port < 0 || port > 65535)
        throw std::invalid_argument("Error: Port is not Valid!");
    SrvConfig.listen = port;
}

void parse_server_name(std::string valueStr, ServerConfig &SrvConfig) {

    std::stringstream ss(valueStr);
    std::string address;

    while (ss >> address)
    {
        SrvConfig.server_name.push_back(address);
    }
    
    //PrintVec(SrvConfig.server_name);
}

void parse_allow_methods(std::string valueStr, LocationConfig &locationObj) {

    std::stringstream ss(valueStr);
    std::string address;

    while (ss >> address)
    {
        locationObj.allow_methods.push_back(address);
    }
    
}



bool isInteger(const std::string& s) {
    if (s.empty()) 
        return false;

    for (size_t i = 0; i < s.length(); ++i) {
        if (!std::isdigit(s[i])) {
            return false;
        }
    }
    return true;
}

//  Error numbers range is - [300-600).
// error_page 404;
// error_page www/html/404.html;
void parse_error_pages(std::string valueStr, ServerConfig &SrvConfig) {
    std::stringstream ss(valueStr);
    std::vector<std::string> tokens;
    std::string token;

    while (ss >> token) {
        tokens.push_back(token);
    }

    if (tokens.size() < 2) {
        throw std::invalid_argument("Error: Invalid error_page directive");
    }

    std::string path = tokens[tokens.size() - 1];
    if (isInteger(path)) {
        throw std::invalid_argument("Error: Invalid error_page path");
    }

    for (size_t i = 0; i < tokens.size() - 1; i++) {
        if (!isInteger(tokens[i])) {
            throw std::invalid_argument("Error: Invalid error code in error_page");
        }

        long status_code = converToInt(tokens[i]);
        if (status_code < 300 || status_code > 599) {
            throw std::invalid_argument("Error: Error code out of range in error_page");
        }
        SrvConfig.error_page[status_code] = path;
    }
}

void autoindex_location(std::string valueStr, LocationConfig &locationObj)
{
    if (valueStr == "on")
        locationObj.autoindex = true;
    else if (valueStr == "off")
        locationObj.autoindex = false;
    else
        throw std::invalid_argument("Error: InValid autoindex!");
}

void check_autoindex(std::string valueStr, ServerConfig &SrvConfig)
{
    if (valueStr == "on")
        SrvConfig.autoindex = true;
    else if (valueStr == "off")
        SrvConfig.autoindex = false;
    else
        throw std::invalid_argument("Error: InValid autoindex!");
}


LocationConfig create_location_object() {
    LocationConfig locationCfg;  
    locationCfg.location_type = "";
    locationCfg.allow_methods.push_back("GET");
    locationCfg.root = "./www/html";
    locationCfg.index = "index.html";
    locationCfg.autoindex = false;
    locationCfg.client_max_body_size = 1*1024*1024;
    locationCfg.cgi_pass = "";

    // std::map<std::string, std::string> returns;
    return locationCfg;
}

// void parse_location(std::string valueStr, ServerConfig &SrvConfig) {

    
// }
// location /upload { # sd
// location /upload  # sd

// location /upload {        
// 	    allow_methods GET POST DELETE;        
// 	    root www/upload;    
//     }
int isValidLocationHeader(const std::string &line, ServerConfig &SrvConfig, std::ifstream &file) {
    int brace_cnt = 0;
    LocationConfig locationObj = create_location_object();

    std::string all_keywords = trimLine(trimComment(line)); // "         #     "
    if (all_keywords.empty()) // has no job i guess
        return 0;

    std::string::size_type pos = all_keywords.find("{");
    if (pos == std::string::npos) {
        brace_cnt++;
    }

    // location /upload
    std::string path;
    std::string locatn;
    std::stringstream ss(line);

    ss >> locatn; // location
    ss >> path; // contains: /upload   need to handle   /upload smethig

    if (path.empty() || path[0] != '/')
        throw std::invalid_argument("Error: location PATH is not Valid!");

    locationObj.location_type = path; // save /upload
    std::string line2;
    while (std::getline(file, line2))
    {
        std::string all_keyword = trimLine(trimComment(line2)); // 	    allow_methods GET POST DELETE;    
        if (all_keyword.empty()) // found nothing or #
            continue;
        if (all_keyword == "{") {
            brace_cnt++;
            continue;;
        }
        if (all_keyword == "}") {
            brace_cnt--;
            break;
        }
        if (brace_cnt > 2 || brace_cnt < 0)
            throw std::invalid_argument("Error: found more than one { or }");


        std::string::size_type pos = all_keyword.find(" ");  // allow_methods   pos   GET POST DELETE;   
        std::string::size_type last_pos = all_keyword.find(";");
        if (pos == std::string::npos || last_pos == std::string::npos)
            return 0;

        std::string after_demicolon = trimLine(all_keyword.substr(last_pos + 1)); // ; after it
        if (!after_demicolon.empty())
            return 0;

        std::string directive = trimLine(all_keyword.substr(0, pos));
        
        std::string value = trimLine(all_keyword.substr(pos + 1, last_pos - (pos + 1))); // 8080
        if (value.empty())
            return 0;


        if (directive == "allow_methods") {
            parse_allow_methods(value, locationObj);
        } else if (directive == "root") {
            locationObj.root = value;
        } else if (directive == "index") {
            locationObj.index = value;
        } else if (directive == "client_max_body_size") {
            locationObj.client_max_body_size = converToInt(value);
        } else if (directive == "autoindex") {
            autoindex_location(value, locationObj);
        }
        else {
            return 0; // error found something else
        }
    }

    // push location object to the class Server config
    SrvConfig.locations.push_back(locationObj);

    return 1;
}





static ServerConfig create_default_values() {
    ServerConfig SrvConfig;  
    SrvConfig.listen = 80;
    SrvConfig.server_name.push_back("localhost");
    SrvConfig.root = "./www/html";
    SrvConfig.index = "index.html";
    SrvConfig.client_max_body_size = 1*1024*1024;
    return SrvConfig;
}


void set_body_size(std::string valueStr, ServerConfig &SrvConfig) {
    // default in megabytes we convert to bytes
    long body_size = converToInt(valueStr);
    SrvConfig.client_max_body_size = body_size * 1024 * 1024;
    
}


static bool parse_server_directive(std::ifstream &file, Server &serverObj) {
    std::string line;
    ServerConfig SrvConfig = create_default_values();

    while (std::getline(file, line))
    {
        std::string all_keyword = trimLine(trimComment(line)); // "listen 8080;"
        if (all_keyword.empty()) // found nothing or #
            continue;
        if (all_keyword == "{") {
            braces_counter++;
            continue;
        }
        if (all_keyword == "}") {
            braces_counter--;
            serverObj.servers.push_back(SrvConfig);
            return 1;
        }

        if (braces_counter > 1 || braces_counter < 0)
            throw std::invalid_argument("Error: found more than one { or }");

        std::string::size_type pos = all_keyword.find(" ");  // "listen  pos  8080;"
        std::string::size_type last_pos = all_keyword.find(";");
        if (pos == std::string::npos)
            return 0;

        std::string directive = trimLine(all_keyword.substr(0, pos));
        if (last_pos == std::string::npos) {
            if (directive == "location") {
                if (!isValidLocationHeader(all_keyword, SrvConfig, file)) {
                    return 0;
                }
                continue;
            }
            return 0;
        }

        std::string after_demicolon = trimLine(all_keyword.substr(last_pos + 1)); // ; after it
        if (!after_demicolon.empty())
            return 0;

        std::string value = trimLine(all_keyword.substr(pos + 1, last_pos - (pos + 1))); // 8080
        if (value.empty())
            return 0;

        if (directive == "listen") {
            parse_port(value, SrvConfig);
        } else if (directive == "server_name") {
            parse_server_name(value, SrvConfig);
        } else if (directive == "root") {
            SrvConfig.root = value;
        } else if (directive == "index") {
            SrvConfig.index = value;
        } else if (directive == "client_max_body_size") {
            set_body_size(value, SrvConfig);
        } else if (directive == "error_page") {
            parse_error_pages(value, SrvConfig);
        } else if (directive == "autoindex") {
            check_autoindex(value, SrvConfig);
        }
        else if (directive == "location") {
            return 0;
        } else {
            return 0; // error found something else
        } 
    }
    if (braces_counter != 0)
        return 0;
    return 1;
}

// # jdfdfk ddfd 
// // "    server {          #   "

int isValidServerHeader(const std::string &line) {
    std::string all_keywords = trimLine(trimComment(line)); // "         #     "
    if (all_keywords.empty())
        return 2;

    std::string::size_type pos = all_keywords.find("{");
    if (pos == std::string::npos)
        return 1;        // server    --> and the { is on the other line
    
    std::string keyword_left = trimLine(all_keywords.substr(0, pos));
    if (keyword_left != "server")
        return 0;

    std::string brace_right = trimLine(all_keywords.substr(pos + 1));
    if (!brace_right.empty())
        return 0;

    braces_counter++; // means we found brace

    return 1;
}



void Server::parse_config(std::string configContent) {

    std::ifstream file(configContent.c_str());
    if (!file.is_open()) {
        throw std::invalid_argument("Error: Could not open configuration file");
    }
  
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') { 
            continue;
        }
        int result = isValidServerHeader(line); // found {
        if (result == 2) { // found comment only #
            continue;
        }
        if (result == 1){
            if (!parse_server_directive(file, *this)) {
                throw std::invalid_argument("Error: missing closing '}' for server block");
            }
            std::cout << "server braces: " << braces_counter << std::endl;
        }
        else {
            throw std::invalid_argument("Error: unknown directive: ");
        }
    } 
}

void Server::print_servers() const {
    std::cout << "=========== Parsed Servers ===========" << std::endl;
    std::cout << "Total servers: " << servers.size() << std::endl;

    for (size_t i = 0; i < servers.size(); ++i) {
        const ServerConfig &cfg = servers[i];
        std::cout << "-- server[" << i << "] --" << std::endl;
        std::cout << "listen: " << cfg.listen << std::endl;
        std::cout << "root: " << cfg.root << std::endl;
        std::cout << "index: " << cfg.index << std::endl;
        std::cout << "client_max_body_size: " << cfg.client_max_body_size << std::endl;
        std::cout << "autoindex: " << (cfg.autoindex ? "on" : "off") << std::endl;

        std::cout << "server_name: ";
        std::vector<std::string>::const_iterator nameIt;
        for (nameIt = cfg.server_name.begin(); nameIt != cfg.server_name.end(); ++nameIt) {
            std::cout << *nameIt << " ";
        }
        std::cout << std::endl;

        std::cout << "error_page:" << std::endl;
        std::map<long, std::string>::const_iterator errIt;
        for (errIt = cfg.error_page.begin(); errIt != cfg.error_page.end(); ++errIt) {
            std::cout << "  " << errIt->first << " -> " << errIt->second << std::endl;
        }

        std::cout << "locations: " << cfg.locations.size() << std::endl;
        for (size_t j = 0; j < cfg.locations.size(); ++j) {
            const LocationConfig &loc = cfg.locations[j];
            std::cout << "  location[" << j << "] path: " << loc.location_type << std::endl;
            std::cout << "  root: " << loc.root << std::endl;
            std::cout << "  index: " << loc.index << std::endl;
            std::cout << "  client_max_body_size: " << loc.client_max_body_size << std::endl;
            std::cout << "  autoindex: " << (loc.autoindex ? "on" : "off") << std::endl;

            std::cout << "  allow_methods: ";
            std::vector<std::string>::const_iterator methodIt;
            for (methodIt = loc.allow_methods.begin(); methodIt != loc.allow_methods.end(); ++methodIt) {
                std::cout << *methodIt << " ";
            }
            std::cout << std::endl;
        }
    }
    std::cout << "======================================" << std::endl;
}

// best way to write it
// if yes:
//     next token must be {
//     anything else → ❌ error
// if no:
//     go to next line
//     skip empty lines
//     expect {