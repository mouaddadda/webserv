#include "ServerConfig.hpp"
#include "ServerManager.hpp"
#include <csignal>

int main(int argc, char **argv)
{
    signal(SIGPIPE, SIG_IGN);
    
    std::rand();

    if (argc != 2)
    {
        std::cerr << "Usage: ./webserv [configuration file]" << std::endl;
        return 1;
    }

    try
    {
        Server configServer;
        configServer.parse_config(argv[1]);
        configServer.print_servers();

        ServerManager manager(configServer.getServers());

        manager.run();
    }
    catch (const std::invalid_argument &e)
    {
        std::cerr << e.what() << std::endl;
        return 1;
    }
    return 0;
}
