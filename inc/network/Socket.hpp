#pragma once

#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <iostream>
#include <string.h>
#include <arpa/inet.h>
#include <fcntl.h>

class Socket {
public:
    static int setupListeningSocket(int port, const std::string& host);
    static int acceptNewClient(int listeningFd);
};
