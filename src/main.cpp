#include "ServerConfig.hpp"
#include "Socket.hpp"

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        std::cerr << "Usage: ./webserv [configuration file]" << std::endl;
        return 1;
    }

    try
    {
        Server obj;
        obj.parse_config(argv[1]);
        // obj.print_servers();
    }
    catch (const std::invalid_argument &e)
    {
        std::cerr << e.what() << std::endl;
        return (1);
    }
    Socket::setupListeningSocket(20, "something");

    return 0;
}
