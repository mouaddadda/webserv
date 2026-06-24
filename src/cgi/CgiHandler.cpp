#include "CgiHandler.hpp"
#include "StringUtils.hpp"
#include <fcntl.h>

CgiHandler::CgiHandler() : _child_pid(-1), _envp(NULL), _argv(NULL)
{
}

// Releases allocated argument and environment arrays.
CgiHandler::~CgiHandler()
{
    _freeArrays();
}

// Validates the CGI script path, initializes state, and starts execution.
void CgiHandler::handleCgiRequest(const HttpRequest &request, Client &client, const std::string &physical_path)
{
    if (!fileExists(physical_path))
        throw CGIException(CGI_INVALID_OUTPUT, "CGI script not found");

    init(request, physical_path, client.getCgiPath());
    execute();
}

// Stores request-specific CGI data and prepares argv/envp.
void CgiHandler::init(const HttpRequest &request, const std::string &physical_path, const std::string &exec_path)
{
    this->physical_path = physical_path;
    this->_executable_path = exec_path;
    this->_request_method = request.getMethod();
    this->pathFileName = request.getSavedFilePath();

    _buildEnv(request);
    _buildArgv();
}

// Builds the argv array used by execve.
void CgiHandler::_buildArgv()
{
    _argv = new char *[3];
    _argv[0] = new char[_executable_path.size() + 1];
    std::strcpy(_argv[0], _executable_path.c_str());

    _argv[1] = new char[physical_path.size() + 1];
    std::strcpy(_argv[1], physical_path.c_str());

    _argv[2] = NULL;
}

// Builds the CGI environment variables from the request headers and metadata.
void CgiHandler::_buildEnv(const HttpRequest &request)
{
    std::vector<std::string> env_vars;

    const std::map<std::string, std::string> &headers = request.getHeaders();
    std::map<std::string, std::string>::const_iterator it;

    for (it = headers.begin(); it != headers.end(); it++)
    {
        std::string header_name = it->first;
        std::string header_value = it->second;

        env_vars.push_back("HTTP_" + header_name + "=" + header_value);
    }

    env_vars.push_back("REQUEST_METHOD=" + request.getMethod());
    env_vars.push_back("QUERY_STRING=" + request.getQuery());
    env_vars.push_back("SERVER_PROTOCOL=" + request.getVersion());
    env_vars.push_back("GATEWAY_INTERFACE=CGI/1.1");
    env_vars.push_back("SERVER_SOFTWARE=42WebServer/1.0");
    env_vars.push_back("REQUEST_URI=" + request.getPath() + (request.getQuery().empty() ? "" : "?" + request.getQuery()));
    env_vars.push_back("SCRIPT_NAME=" + request.getPath());
    env_vars.push_back("PATH_INFO=" + request.getPath());
    env_vars.push_back("REDIRECT_STATUS=200");
    env_vars.push_back("SCRIPT_FILENAME=" + physical_path);

    it = headers.find("Content-Length");
    if (it != headers.end())
        env_vars.push_back("CONTENT_LENGTH=" + it->second);
    it = headers.find("Content-Type");
    if (it != headers.end())
        env_vars.push_back("CONTENT_TYPE=" + it->second);

    _envp = new char *[env_vars.size() + 1];
    for (size_t i = 0; i < env_vars.size(); i++)
    {
        _envp[i] = new char[env_vars[i].size() + 1];
        std::strcpy(_envp[i], env_vars[i].c_str());
    }
    _envp[env_vars.size()] = NULL;
}

// Sets up stdin/stdout for the child process and executes the CGI program.
void CgiHandler::childProcess()
{   // use a saved POST body file as CGI stdin.
    if (_request_method == "POST" && !pathFileName.empty())
    {
        int fileFd = open(pathFileName.c_str(), O_RDONLY);
        dup2(fileFd, STDIN_FILENO);
        close(fileFd);
    }
    else { // use the pipe as CGI stdin, typically for data coming from the parent process.
        dup2(_pipe_in[0], STDIN_FILENO);
    }
    dup2(_pipe_out[1], STDOUT_FILENO);

    close(_pipe_in[0]);
    close(_pipe_in[1]);
    close(_pipe_out[0]);
    close(_pipe_out[1]);

    execve(_argv[0], _argv, _envp);
    throw CGIException(CGI_EXEC_FAILURE, "Execve creation failed");
}

// Closes unused pipe ends in the parent process.
void CgiHandler::parentProcess()
{
    close(_pipe_in[0]);
    close(_pipe_out[1]);
    close(_pipe_in[1]);
}

// Creates pipes, forks, and dispatches parent/child execution paths.
void CgiHandler::execute()
{
    if (pipe(_pipe_in) == -1 || pipe(_pipe_out) == -1)
        throw CGIException(CGI_PIPE_FAILURE, "Pipe creation failed");

    pid_t pid = fork();
    if (pid == -1)
        throw CGIException(CGI_FORK_FAILURE, "Fork failed");

    if (pid == 0)
        childProcess();
    else
    {
        _child_pid = pid;
        parentProcess();
    }
}

// Returns the read end of the CGI stdout pipe.
int CgiHandler::getReadFd() const
{
    return _pipe_out[0];
}

// Returns the write end of the CGI stdin pipe.
int CgiHandler::getWriteFd() const
{
    return _pipe_in[1];
}

// Returns the child process id.
pid_t CgiHandler::getPid() const
{
    return _child_pid;
}

// Frees allocated argv and envp arrays.
void CgiHandler::_freeArrays()
{
    if (_argv)
    {
        for (int i = 0; _argv[i] != NULL; ++i)
            delete[] _argv[i];
        delete[] _argv;
    }
    if (_envp)
    {
        for (int i = 0; _envp[i] != NULL; ++i)
            delete[] _envp[i];
        delete[] _envp;
    }
}
