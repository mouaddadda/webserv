#include "LocationConfig.hpp"
#include "ServerConfig.hpp"

std::string normalizeUri(std::string  url_path) {
    std::string normalized_path;
    bool last_was_slash = false;

    for (size_t i = 0; i < url_path.length(); ++i) {
        if (url_path[i] == '/') { // /
            if (!last_was_slash) {
                normalized_path += '/';
                last_was_slash = true;
            }
        } else {
            normalized_path += url_path[i];
            last_was_slash = false;
        }
    }
    if (normalized_path.length() > 1 && normalized_path[normalized_path.length() - 1] == '/') {
        normalized_path = normalized_path.substr(0, normalized_path.length() - 1);
    }
    return normalized_path;
}


void parse_allow_methods(std::string valueStr, LocationConfig &locationObj)
{

    std::stringstream ss(valueStr);
    std::string address;

    while (ss >> address)
    {
        if (address != "GET" && address != "POST" && address != "DELETE")
            throw std::invalid_argument("Error: Invalid method in allow_methods directive");
        locationObj.addAllowMethod(address);
    }
}

void parse_cgi(std::string valueStr, LocationConfig &locationObj)
{

    std::stringstream ss(valueStr);
    std::string ext, path;

    if (!(ss >> ext))
        throw std::invalid_argument("Error: missing CGI extension in cgi directive");
    if (!(ss >> path))
        throw std::invalid_argument("Error: missing CGI executable path in cgi directive");
    std::string leftover;
    if (ss >> leftover)
        throw std::invalid_argument("Error: too many arguments in cgi directive");

    if (ext.empty() || ext[0] != '.')
        throw std::invalid_argument("Error: CGI extension must start with '.'");
    if (path.empty())
        throw std::invalid_argument("Error: CGI path is empty");

    locationObj.addCgiPass(ext, path);
}

long converToInt(std::string valueStr)
{
    std::stringstream ss(valueStr);
    long port;
    char leftover;

    if (!(ss >> port) || (ss >> leftover))
        throw std::invalid_argument("Error: number is not Valid!");
    return port;
}

void parse_returns(std::string valueStr, LocationConfig &locationObj)
{
    std::stringstream ss(valueStr);
    std::string sts_code;
    std::string path;
    std::string leftover;

    if (!(ss >> sts_code))
    {
        throw std::invalid_argument("Error: Missing status code in return directive");
    }

    long status_code = converToInt(sts_code);
    if (status_code < 300 || status_code > 599)
    {
        throw std::invalid_argument("Error: code out of range in return directive");
    }

    if (ss >> path)
    {
        if (ss >> leftover)
        {
            throw std::invalid_argument("Error: Too many arguments in return directive");
        }
        locationObj.setReturn(status_code, path);
        return;
    }
    else
    {
        throw std::invalid_argument("Error: missing the path return directive");
    }
    locationObj.setReturn(status_code, "");
}

int locationHeader_helper(std::string value, std::string directive, LocationConfig &locationObj)
{
    if (directive == "allow_methods")
    {
        parse_allow_methods(value, locationObj);
    }
    else if (directive == "root")
    {
        locationObj.setRoot(parse_key_value(value));
    }
    else if (directive == "index")
    {
        locationObj.setIndex(parse_key_value(value));
    }
    else if (directive == "client_max_body_size")
    {
        locationObj.setClientMaxBodySize(set_body_size(value));
    }
    else if (directive == "autoindex")
    {
        locationObj.setAutoindex(check_autoindex(value));
    }
    else if (directive == "cgi")
    {
        parse_cgi(value, locationObj);
    }
    else if (directive == "return")
    {
        parse_returns(value, locationObj);
    }
    else
    {
        return 0;
    }
    return 1;
}

int isValidLocationHeader(const std::string &line, ServerConfig &SrvConfig, std::ifstream &file)
{
    int brace_cnt = 0;
    LocationConfig locationObj;
    std::string all_keywords = trimLine(trimComment(line)); // "         #     "
    if (all_keywords.empty())                               // has no job i guess
        return 0;
    std::string::size_type pos = all_keywords.find("{");
    if (pos == std::string::npos)
    {
        brace_cnt++;
    }
    // location /upload
    std::string path;
    std::string locatn;
    std::stringstream ss(line);
    ss >> locatn; // location
    ss >> path;   // contains: /upload   need to handle   /upload smethig
    if (path.empty() || path[0] != '/')
        throw std::invalid_argument("Error: location PATH is not Valid!");

    locationObj.setLocationType(normalizeUri(path)); // save /upload
    std::string line2;
    while (std::getline(file, line2))
    {
        std::string all_keyword = trimLine(trimComment(line2)); // 	    allow_methods GET POST DELETE;
        if (all_keyword.empty())                                // found nothing or #
            continue;
        else if (all_keyword == "{")
        {
            brace_cnt++;
            continue;
        }
        else if (all_keyword == "}")
        {
            brace_cnt--;
            break;
        }
        else if (brace_cnt > 2 || brace_cnt < 0)
            throw std::invalid_argument("Error: found more than one { or }");
        std::string::size_type pos = all_keyword.find(" "); // allow_methods   pos   GET POST DELETE;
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
        if (!locationHeader_helper(value, directive, locationObj))
        {
            return 0;
        }
    }
    // added this
    locationObj.applyServerDefaults(SrvConfig);

    // push location object to the class Server config
    SrvConfig.addLocation(locationObj);
    return 1;
}
