#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cstring>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <cerrno>
#include <sstream>

class Client {
public:
    Client(const std::string &port, const std::string &password);
    ~Client();

    void run();

private:
    // Attributes
    //

    // Methods
    //
}
#endif