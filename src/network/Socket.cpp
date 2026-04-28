#include "Socket.hpp"
#include <arpa/inet.h> 
#include <netdb.h>  
#include <unistd.h>

int Socket::setupListeningSocket(int port, const std::string& host) {

    (void) host;
    struct sockaddr_in address;

    // use memset 
    // memset(&address, 0, sizeof(address));

    int fd_Server = socket(AF_INET, SOCK_STREAM, 0);
    if (fd_Server == -1)
        throw std::invalid_argument("Error: with socket creation.");
    
    address.sin_addr.s_addr = INADDR_ANY; // host 102.10.01

    // 2. Set options
    int opt = 1;
    if (setsockopt(fd_Server, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {

        close(fd_Server);
        throw std::invalid_argument("Error: with set options Failed.");
    }
    // in_addr_t ip = inet_addr(host.c_str());
    // if (ip != INADDR_NONE) {
    //     address.sin_addr.s_addr = ip;
    // } 
    // else {
    //     // 3. If it wasn't an IP, treat it as a hostname (e.g., "localhost")
    //     struct hostent* host_entry = gethostbyname(host.c_str());
        
    //     if (host_entry == NULL) {
    //         throw std::invalid_argument("Error: Could not resolve hostname: " + host);
    //     }
    //     // Copy the resolved IP from the hostent struct into our address struct
    //     address.sin_addr.s_addr = *((in_addr_t*)host_entry->h_addr_list[0]);
    // }
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    
    if (bind(fd_Server, (struct sockaddr *)&address, sizeof(address)) == -1) {
        close(fd_Server);
        throw std::invalid_argument("Error: Bind failed. Port in use?");
        
    }

    if (listen(fd_Server, 10) == -1) { // SOMAXCONN : usually 128 or more
        close(fd_Server);
        throw std::invalid_argument("Error: Listen failed");
    }

    return fd_Server;
}

 
int Socket::acceptNewClient(int listeningFd) {
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);

    // client_addr & client_len are Optional you can set them to NULL 
    int client_fd = accept(listeningFd, (struct sockaddr *)&client_addr, &client_len);
    if (client_fd == -1) {
        throw std::invalid_argument("Error: Failed to grab connection.");
    }
    return client_fd;
}