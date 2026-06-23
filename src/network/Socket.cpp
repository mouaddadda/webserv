#include "Socket.hpp"
#include <sstream>

int Socket::setupListeningSocket(int port, const std::string& host) {
    struct addrinfo hints, *res;
    int fd_Server;

    std::stringstream ss;
    ss << port;
    std::string portStr = ss.str();

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;             // IPv4
    hints.ai_socktype = SOCK_STREAM;       // TCP stream sockets

    // 3. Call getaddrinfo to resolve "localhost" or "127.0.0.1"
    int status = getaddrinfo(host.c_str(), portStr.c_str(), &hints, &res);
    if (status != 0) {
        throw std::invalid_argument(std::string("Error: getaddrinfo failed: ") + gai_strerror(status));
    }
    // 4. Create the socket using the exact family/type getaddrinfo found
    fd_Server = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (fd_Server == -1) {
        freeaddrinfo(res); // Prevent memory leaks before throwing!
        throw std::invalid_argument("Error: with socket creation.");
    }
    // 5. Set socket options (SO_REUSEADDR)
    int opt = 1;
    if (setsockopt(fd_Server, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {
        close(fd_Server);
        freeaddrinfo(res);
        throw std::invalid_argument("Error: with set options Failed.");
    }
    // 6. Bind the socket using the pre-built address structure from getaddrinfo
    if (bind(fd_Server, res->ai_addr, res->ai_addrlen) == -1) {
        close(fd_Server);
        freeaddrinfo(res);
        throw std::invalid_argument("Error: Bind failed. Port in use?");
    }
    // 7. Free the linked list allocated by getaddrinfo to prevent memory leaks
    freeaddrinfo(res);
    // 8. Listen (Increased backlog from 10 to SOMAXCONN for better traffic handling)
    if (listen(fd_Server, SOMAXCONN) == -1) { 
        close(fd_Server);
        throw std::invalid_argument("Error: Listen failed");
    }
      // ADD THIS: Set socket to non-blocking mode for epoll/poll
// If you don't set listening socket to non-blocking, accept() could block your entire event loop.
    if (fcntl(fd_Server, F_SETFL, O_NONBLOCK) == -1) {
        close(fd_Server);
        throw std::invalid_argument("Error: Failed to set socket to non-blocking");
    }
    return fd_Server;
}

// int Socket::setupListeningSocket(int port, const std::string& host) {

//     struct sockaddr_in address;

//     memset(&address, 0, sizeof(address));

//     int fd_Server = socket(AF_INET, SOCK_STREAM, 0);
//     if (fd_Server == -1)
//         throw std::invalid_argument("Error: with socket creation.");
    
//     // 2. Set options
//     int opt = 1;
//     if (setsockopt(fd_Server, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) == -1) {

//         close(fd_Server);
//         throw std::invalid_argument("Error: with set options Failed.");
//     }

//     in_addr_t ip = inet_addr(host.c_str());
//     if (ip != INADDR_NONE) {
//         address.sin_addr.s_addr = ip;
//         std::cout << "\n\nBinding to specific IP: " << host << std::endl;
//     }
//     else {
//         address.sin_addr.s_addr = INADDR_ANY;
//     }
//     address.sin_family = AF_INET;
//     address.sin_port = htons(port);
    
//     if (bind(fd_Server, (struct sockaddr *)&address, sizeof(address)) == -1) {
//         close(fd_Server);
//         throw std::invalid_argument("Error: Bind failed. Port in use?");

//     }

//     if (listen(fd_Server, SOMAXCONN) == -1) { // SOMAXCONN : usually 128 or more
//         close(fd_Server);
//         throw std::invalid_argument("Error: Listen failed");
//     }

//     // ADD THIS: Set socket to non-blocking mode for epoll/poll
// // If you don't set listening socket to non-blocking, accept() could block your entire event loop.
//     if (fcntl(fd_Server, F_SETFL, O_NONBLOCK) == -1) {
//         close(fd_Server);
//         throw std::invalid_argument("Error: Failed to set socket to non-blocking");
//     }

//     return fd_Server;
// }

 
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
