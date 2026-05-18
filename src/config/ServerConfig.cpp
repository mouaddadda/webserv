#include "ServerConfig.hpp"

static int braces_counter = 0;

std::string trimLine(const std::string &str)
{
    std::size_t start = 0;
    std::size_t end = str.size();

    while (start < end && std::isspace((str[start])))
    {
        ++start;
    }
    while (end > start && std::isspace((str[end - 1])))
    {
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

void parse_port(std::string valueStr, ServerConfig &SrvConfig)
{
    std::stringstream ss(valueStr);
    std::string port_string;

    while (ss >> port_string)
    {
        long port = converToInt(port_string);
        if (port < 0 || port > 65535)
            throw std::invalid_argument("Error: Port is not Valid!");
        SrvConfig.setListen(port);
    }

}

void parse_server_name(std::string valueStr, ServerConfig &SrvConfig)
{
    std::stringstream ss(valueStr);
    std::string address;

    while (ss >> address)
    {
        SrvConfig.addServerName(address);
    }
}

bool isInteger(const std::string &s)
{
    if (s.empty())
        return false;

    for (size_t i = 0; i < s.length(); ++i)
    {
        if (!std::isdigit(s[i]))
        {
            return false;
        }
    }
    return true;
}

bool check_autoindex(std::string valueStr)
{
    if (valueStr == "on")
        return true;
    else if (valueStr == "off")
        return false;
    else
        throw std::invalid_argument("Error: InValid autoindex!");
}

long set_body_size(std::string valueStr)
{
    // default in megabytes we convert to bytes
    long body_size = converToInt(valueStr) * 1024 * 1024;
    std::cout << "client_max_body_size set to: " << body_size << " bytes" << std::endl;
    return body_size;
}

void parse_error_pages(std::string valueStr, ServerConfig &SrvConfig)
{
    std::stringstream ss(valueStr);
    std::vector<std::string> tokens;
    std::string token;

    while (ss >> token)
    {
        tokens.push_back(token);
    }

    if (tokens.size() < 2)
    {
        throw std::invalid_argument("Error: Invalid error_page directive");
    }

    std::string path = tokens[tokens.size() - 1];
    if (isInteger(path))
    {
        throw std::invalid_argument("Error: Invalid error_page path");
    }
    for (size_t i = 0; i < tokens.size() - 1; i++)
    {
        if (!isInteger(tokens[i]))
        {
            throw std::invalid_argument("Error: Invalid error code in error_page");
        }

        long status_code = converToInt(tokens[i]);
        if (status_code < 300 || status_code > 599)
        {
            throw std::invalid_argument("Error: Error code out of range in error_page");
        }
        SrvConfig.setErrorPage(status_code, path);
    }
}

std::string parse_key_value(std::string valueStr)
{
    std::string value;
    std::string leftover;
    std::stringstream ss(valueStr);

    ss >> value; // index.htl

    if (ss >> leftover) // somethings else
        throw std::invalid_argument("Error: contains more than one argument");

    return value;
}

bool server_directive_helper(std::string value, std::string directive, ServerConfig &SrvConfig)
{
    if (directive == "listen")
    {
        parse_port(value, SrvConfig);
    }
    else if (directive == "server_name")
    {
        parse_server_name(value, SrvConfig);
    }
    else if (directive == "root")
    {
        SrvConfig.setRoot(parse_key_value(value));
    }
    else if (directive == "index")
    {
        SrvConfig.setIndex(parse_key_value(value));
    }
    else if (directive == "client_max_body_size")
    {
        SrvConfig.setClientMaxBodySize(set_body_size(value));
    }
    else if (directive == "error_page")
    {
        parse_error_pages(value, SrvConfig);
    }
    else if (directive == "autoindex")
    {
        SrvConfig.setAutoindex(check_autoindex(value));
    }
    else
    {
        return 0;
    }
    return 1;
}

static bool parse_server_directive(std::ifstream &file, Server &serverObj)
{
    std::string line;
    ServerConfig SrvConfig;

    while (std::getline(file, line))
    {
        std::string all_keyword = trimLine(trimComment(line)); // "listen 8080;"
        if (all_keyword.empty())                               // found nothing or #
            continue;
        else if (all_keyword == "{")
        {
            braces_counter++;
            continue;
        }
        else if (all_keyword == "}")
        {
            braces_counter--;
            serverObj.addServer(SrvConfig);
            return 1;
        }
        if (braces_counter > 1 || braces_counter < 0)
            throw std::invalid_argument("Error: found more than one { or }");

        std::string::size_type pos = all_keyword.find(" "); // "listen  pos  8080;"
        std::string::size_type last_pos = all_keyword.find(";");
        if (pos == std::string::npos)
            return 0;

        std::string directive = trimLine(all_keyword.substr(0, pos));
        if (last_pos == std::string::npos)
        {
            if (directive == "location")
            {
                if (!isValidLocationHeader(all_keyword, SrvConfig, file))
                {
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
        if (value.empty())                                                               // cases (if only key found like (listen ;))
            return 0;
        if (!server_directive_helper(value, directive, SrvConfig))
        {
            return 0;
        }
    }
    if (braces_counter != 0)
        return 0;
    return 1;
}

int isValidServerHeader(const std::string &line)
{
    std::string all_keywords = trimLine(trimComment(line)); // "         #     "
    if (all_keywords.empty())
        return 2;

    std::string::size_type pos = all_keywords.find("{");
    if (pos == std::string::npos)
        return 1; // server    --> and the { is on the other line

    std::string keyword_left = trimLine(all_keywords.substr(0, pos));
    if (keyword_left != "server")
        return 0;

    std::string brace_right = trimLine(all_keywords.substr(pos + 1));
    if (!brace_right.empty())
        return 0;

    braces_counter++; // means we found brace

    return 1;
}

void Server::parse_config(std::string configContent)
{

    std::ifstream file(configContent.c_str());
    if (!file.is_open())
    {
        throw std::invalid_argument("Error: Could not open configuration file");
    }

    std::string line;
    while (std::getline(file, line))
    {
        if (line.empty() || line[0] == '#')
        {
            continue;
        }
        int result = isValidServerHeader(line); // found {
        if (result == 2)
        { // found comment only #
            continue;
        }
        if (result == 1)
        {
            if (!parse_server_directive(file, *this))
            {
                throw std::invalid_argument("Error: invalid directive");
            }
        }
        else
        {
            throw std::invalid_argument("Error: unknown directive: ");
        }
    }
}

void Server::print_servers() const
{
    std::cout << "=========== Parsed Servers ===========" << std::endl;
    std::cout << "Total servers: " << getServers().size() << std::endl;

    for (size_t i = 0; i < getServers().size(); ++i)
    {
        const ServerConfig &cfg = getServers()[i];
        std::cout << "-- server[" << i << "] --" << std::endl;
        std::cout << "listen: " ;
        std::vector<long> portname = cfg.getListen();
        for (size_t i = 0; i < portname.size(); i++)
        {
            std::cout << portname[i] << " ";
        }
        std::cout << std::endl;


        std::cout << "root: " << cfg.getRoot() << std::endl;
        std::cout << "index: " << cfg.getIndex() << std::endl;
        std::cout << "client_max_body_size: " << cfg.getClientMaxBodySize() << std::endl;
        std::cout << "autoindex: " << (cfg.getAutoindex() ? "on" : "off") << std::endl;

        std::cout << "server_name: ";
        std::vector<std::string>::const_iterator nameIt;
        for (nameIt = cfg.getServerNames().begin(); nameIt != cfg.getServerNames().end(); ++nameIt)
        {
            std::cout << *nameIt << " ";
        }
        std::cout << std::endl;

        std::cout << "error_page:" << std::endl;
        std::map<long, std::string>::const_iterator errIt;
        for (errIt = cfg.getErrorPages().begin(); errIt != cfg.getErrorPages().end(); ++errIt)
        {
            std::cout << "  " << errIt->first << " -> " << errIt->second << std::endl;
        }

        std::cout << "locations: " << cfg.getLocations().size() << std::endl;
        for (size_t j = 0; j < cfg.getLocations().size(); ++j)
        {
            const LocationConfig &loc = cfg.getLocations()[j];
            std::cout << "  location[" << j << "] path: " << loc.getLocationType() << std::endl;
            std::cout << "  root: " << loc.getRoot() << std::endl;
            std::cout << "  index: " << loc.getIndex() << std::endl;
            std::cout << "  client_max_body_size: " << loc.getClientMaxBodySize() << std::endl;
            std::cout << "  autoindex: " << (loc.getAutoindex() ? "on" : "off") << std::endl;

            std::cout << "  allow_methods: ";
            std::vector<std::string>::const_iterator methodIt;
            for (methodIt = loc.getAllowMethods().begin(); methodIt != loc.getAllowMethods().end(); ++methodIt)
            {
                std::cout << *methodIt << " ";
            }
            std::cout << std::endl;

            std::cout << "  cgi: ";
            std::map<std::string, std::string>::const_iterator cgii;
            for (cgii = loc.getCgiPass().begin(); cgii != loc.getCgiPass().end(); ++cgii)
            {
                std::cout << cgii->first << "->" << cgii->second << " ";
            }
            std::cout << std::endl;

            std::cout << "returns:" << std::endl;
            std::map<long, std::string>::const_iterator retur;
            for (retur = loc.getReturns().begin(); retur != loc.getReturns().end(); ++retur)
            {
                std::cout << "  " << retur->first << " -> " << retur->second << std::endl;
            }
        }
    }
    std::cout << "======================================" << std::endl;
}

std::string ServerConfig::getCustomErrorPage(int statusCode) const
{
    std::map<long, std::string>::const_iterator it = error_page.find(statusCode);

    if (it != error_page.end())
        return it->second;

    return "/www/errors/default_error.html";
}