#include "ServerConfig.hpp"


static bool readConfigFile(const std::string &path, std::string &content)
{
    std::ifstream file(path.c_str());
    if (!file.is_open())
        return false;

    return true;
}

std::string trimKey(const std::string& str, int index)
{
    int start = index;
    while (std::isspace(str[index]) && index < str.size()) {
        ++index; 
    }

    return str.substr(start, index - start);
}

std::string trimLine(const std::string& str)
{
    std::size_t start = 0;
    std::size_t end = str.size();

    while (start < end && std::isspace(str[start])) {
        ++start; 
    }
    while (end > start && std::isspace(str[end - 1])) {
        --end;
    }
    return str.substr(start, end - start);
}


std::string parse_server_directive(const std::string serverLine) {
    std::istringstream iss(line);
    std::string directive;
    iss >> directive;


}

// "    listen 8080 442 1223;   # error"
// listen 8080 442 1223;   # error
//     server_name localhost 10024.45; # okay

//     root www/html;    
//     index index.html;

//     client_max_body_size 10;
    
//     error_page 404 www/html/404.html;    
//     error_page 404 ./errors/404.html;

void parse_port(std::string valueStr) {
    std::stringstream ss(valueStr);
    int port;
    char leftover;

    if (!(ss >> port) || (ss >> leftover)) {
        if (port < 0 || port > 65535)
            return false;
    }
    SrvConfig.listen = integer;
}
void parse_server_directive(std::ifstream &file)
{
    std::string line;
    
    ServerConfig SrvConfig;

    while (std::getline(file, line))
    {
        std::string all_keyword = trimLine(trimComment(line)); // "listen 8080;"
        if (all_keyword.empty())
            return ;

        std::string::size_type pos = all_keyword.find(" ");
        if (pos == std::string::npos)
            return 0;
        std::string directive = trimLine(all_keyword.substr(0, pos));

         if (directive == "listen") {
            std::string::size_type last_pos = all_keyword.find(";");
            if (last_pos == std::string::npos)
                return 0;
            std::string value = trimLine(all_keyword.substr(pos + 1, last_pos)); 
            parse_port(value);
        } else if (directive == "server_name") {
            std::string directive_value;
            iss >> directive_value;
            server_name = directive_value;
        } else if (directive == "root") {
            std::string::size_type last_pos = all_keyword.find(";");
            if (last_pos == std::string::npos)
                return 0;
            std::string value = trimLine(all_keyword.substr(pos + 1, last_pos)); 
             
            lksdflf
            SrvConfig.root = value
        } else if (directive == "client_max_body_size") {
            std::string value = trimLine(all_keyword.substr(pos + 1, all_keyword.find(";")));
            SrvConfig.index = value
        } else if (directive == "index") {
            std::string value = trimLine(all_keyword.substr(pos + 1, all_keyword.find(";")));
            SrvConfig.index = value
        } 
        
        else if (directive == "location") {
            std::string directive_value;
            iss >> directive_value;
            parse_location(directive_value);
        } else if (directive == "error_page") {
            std::string error_code, page_path;
            iss >> error_code >> page_path;
            error_page[error_code] = page_path; 
        }
        
    }
    return false;
}

// # jdfdfk ddfd 
// // "    server {          #   "
int isValidServerHeader(const std::string &line) {
    std::string all_keywords = trimLine(trimComment(line)); // "         #     "
    if (all_keywords.empty())
        return 2;

    std::string::size_type pos = all_keywords.find("{");
    if (pos == std::string::npos)
        return 0;

    std::string keyword_left = trimLine(all_keywords.substr(0, pos));
    if (keyword_left != "server")
        return 0;


    std::string keyword_right = trimLine(all_keywords.substr(pos + 1));
    if (!keyword_right.empty())
        return 0;

    if (keyword_right == "{")
        counter++;
    return 1;
}

std::string trimComment(const std::string &line)
{
    std::string::size_type p = line.find('#');
    if (p == std::string::npos)
        return line;
    return line.substr(0, p);
}

void parse_config(const std::string &configPath) {

  std::ifstream file(configPath.c_str());
  if (!file.is_open()) {
    std::cerr << "Error: could not open file." << std::endl;
    return;
  }
  
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty() || line[0] == '#') { 
            continue;
        }
        int result = isValidServerHeader(line);
        if (result == 2) {
            continue;
        }
        if (result == 1)
        {
            if (!parse_server_directive(file))
            {
                std::cerr << "Error: missing closing '}' for server block\n";
                return;
            }
        }
        else {
          std::cerr << "Error: unknown directive: " << string_keyword << std::endl;
        }


    } 
  
}


int main(int argc, char **argv)
{
    if (argc != 2)
    {
        std::cerr << "Usage: ./webserv [configuration file]" << std::endl;
        return 1;
    }

    try {
        ServerConfig obj;
        obj.parse_config(argv[1]);

    }
    catch (const std::invalid_argument& e) {
        std::cerr << e.what() << std::endl;
        return (1);
    }

    parse_config(argv[1]);
    return 0;
}
