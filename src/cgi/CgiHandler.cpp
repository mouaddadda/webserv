#include "CgiHandler.hpp"
#include "StringUtils.hpp"




CgiHandler::CgiHandler() : _child_pid(-1), _envp(NULL), _argv(NULL)
{
}

CgiHandler::~CgiHandler()
{
    _freeArrays();
}



void CgiHandler::handleCgiRequest(const HttpRequest &request, Client &client, const std::string &physical_path)
{
    std::cout << "script path: " << physical_path << std::endl;
    std::cout << "executable path: " << client.getCgiPath()  << std::endl;
    if (!fileExists(physical_path))
    {
        throw CGIException(CGI_INVALID_OUTPUT, "CGI script not found");
    }

    init(request, physical_path, client.getCgiPath());
    execute();
}

void CgiHandler::init(const HttpRequest &request, const std::string &physical_path, const std::string &exec_path)
{

    this->physical_path = physical_path;
    this->_executable_path = exec_path;


    this->_request_method = request.getMethod();
    this->_cgi_input = request.getBody();

    _buildEnv(request);
    _buildArgv();
}

void CgiHandler::_buildArgv()
{
    _argv = new char *[3];
    _argv[0] = new char[_executable_path.size() + 1];
    std::strcpy(_argv[0], _executable_path.c_str());

    _argv[1] = new char[physical_path.size() + 1];
    std::strcpy(_argv[1], physical_path.c_str());

    _argv[2] = NULL; // Null-terminate the array
}

void CgiHandler::_buildEnv(const HttpRequest &request)
{
    std::vector<std::string> env_vars;

    std::map<std::string, std::string> headers = request.getHeaders();
    std::map<std::string, std::string>::const_iterator it;

    for (it = headers.begin(); it != headers.end(); it++)
    {

        std::string header_name = it->first;
        std::string header_value = it->second;
        // convert header name to uppercase and replace '-' with '_'

        env_vars.push_back("HTTP_" + header_name + "=" + header_value);
    }

    env_vars.push_back("REQUEST_METHOD=" + request.getMethod());
    env_vars.push_back("QUERY_STRING=" + request.getQuery());
    env_vars.push_back("SERVER_PROTOCOL=" + request.getVersion());
    env_vars.push_back("GATEWAY_INTERFACE=CGI/1.1");
    env_vars.push_back("SERVER_SOFTWARE=MyWebServer/1.0");
    env_vars.push_back("REDIRECT_STATUS=200");
    env_vars.push_back("SCRIPT_FILENAME=" + physical_path); 




    _envp = new char *[env_vars.size() + 1];
    for (size_t i = 0; i < env_vars.size(); i++)
    {
        _envp[i] = new char[env_vars[i].size() + 1];
        std::strcpy(_envp[i], env_vars[i].c_str());
    }
    _envp[env_vars.size()] = NULL;
}

void CgiHandler::childProcess()
{
    dup2(_pipe_in[0], STDIN_FILENO);
    dup2(_pipe_out[1], STDOUT_FILENO);

    close(_pipe_in[0]);
    close(_pipe_in[1]);
    close(_pipe_out[0]);
    close(_pipe_out[1]);

    execve(_argv[0], _argv, _envp);
    throw CGIException(CGI_EXEC_FAILURE, "Execve creation failed");
}
void CgiHandler::parentProcess()
{

    close(_pipe_in[0]);
    close(_pipe_out[1]);
    if (this->_request_method == "POST")
    {
        if (!_cgi_input.empty())
        {
            write(_pipe_in[1], &_cgi_input[0], _cgi_input.size());
        }
    }

    close(_pipe_in[1]);


}

void CgiHandler::execute()
{
    if (pipe(_pipe_in) == -1 || pipe(_pipe_out) == -1)
    {
        throw CGIException(CGI_PIPE_FAILURE, "Pipe creation failed");
    }

    pid_t pid = fork();
    if (pid == -1)
        throw CGIException(CGI_FORK_FAILURE, "Fork failed");

    if (pid == 0)
    {
        childProcess();
    }
    else
    { // Parent process (Web Server)
        _child_pid = pid;
        parentProcess();
    }
}

int CgiHandler::getReadFd() const
{
    return _pipe_out[0];
}
int CgiHandler::getWriteFd() const
{
    return _pipe_in[1];
}
pid_t CgiHandler::getPid() const
{
    return _child_pid;
}

// In a non-blocking server, a client might disconnect while the Python script is still running.
//  If that happens, you need a way to aggressively shut down the CGI. 
//  clear() should close the remaining pipes and optionally send a kill(_child_pid, SIGKILL) to ensure the orphaned script stops running.
void CgiHandler::clear()
{
    if (_child_pid > 0)
    {
        kill(_child_pid, SIGKILL);
        waitpid(_child_pid, NULL, 0);
    }
    close(_pipe_in[0]);
    close(_pipe_in[1]);
    close(_pipe_out[0]);
    close(_pipe_out[1]);
}

void    CgiHandler::_freeArrays()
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

std::vector<char> CgiHandler::getOutput() const
{
    return _cgi_output;
}
