#ifndef CHANNEL_HPP
#define CHANNEL_HPP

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

class Channel {
public:
    Channel(const std::string &port, const std::string &password);
    ~Channel();

    void run();

private:
    // Attributes
    //

    // Methods
    //
}
#endif