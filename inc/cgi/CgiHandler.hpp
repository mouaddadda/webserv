#ifndef CGIHANDLER_HPP
#define CGIHANDLER_HPP

#include <string>
#include <map>
#include <vector>
#include <sys/types.h>
#include <cstring>
#include <iostream>
#include <unistd.h>
#include <sys/wait.h>

#include "CGIException.hpp"
#include "Client.hpp"

enum CGIError {
    CGI_SUCCESS,
    CGI_FORK_FAILURE,
    CGI_PIPE_FAILURE,
    CGI_EXEC_FAILURE,
    CGI_TIMEOUT,
    CGI_INVALID_OUTPUT
};



class HttpRequest;
class ServerConfig;

class CgiHandler {
private:

    pid_t   _child_pid;
    int     _pipe_in[2]; 
    int     _pipe_out[2];

    std::string physical_path;       // e.g., "www/cgi/script.py"
    std::string _executable_path;   // e.g., "/usr/bin/python3"
    std::string _request_method;    // e.g., "GET" or "POST"

    std::vector<char> _cgi_output;    // Buffer to store CGI output for Track B to read
    std::vector<char> _cgi_input;     // Buffer to store CGI input (POST body) for Track B to write

    char**  _envp;
    char**  _argv;

    void    _buildEnv(const HttpRequest& request);
    void    _buildArgv();
    void    _freeArrays(); // Crucial for preventing memory leaks!

    void childProcess();
    void parentProcess();

public:
    CgiHandler();
    ~CgiHandler();

    void handleCgiRequest(const HttpRequest &request, Client &client, const std::string& script_path);

    void    init(const HttpRequest& request, const std::string& script_path, const std::string& exec_path);

    // Throws an exception if system calls fail
    void    execute();

    int     getReadFd() const;
    int     getWriteFd() const;
    std::vector<char> getOutput() const; // For Track B to retrieve CGI output
    
    pid_t   getPid() const;

    // --- Cleanup ---
    // Called when Track B finishes reading, or if the connection drops
    void    clear(); 
};

#endif
