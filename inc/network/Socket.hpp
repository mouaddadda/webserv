#pragma once

#include <sys/socket.h>
#include <iostream>
#include <netinet/in.h>

// Track A's Code: Socket.hpp
class Socket {
public:
    // Opens the door to the internet and returns the listening File Descriptor
    static int setupListeningSocket(int port, const std::string& host);

    // Lets a new user in and returns their specific client File Descriptor
    static int acceptNewClient(int listeningFd);
};