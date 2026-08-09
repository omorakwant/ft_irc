#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <string>
#include <set>
#include <sstream>
#include <iostream>

class Client {
private:
    int         _fd;
    std::string _hostname;
    int         _port;
    std::string _nickname;
    std::string _username;
    std::string _realname;
    bool        _passOK;
    bool        _registered;
    std::string _readBuffer;
    std::string _writeBuffer;
    std::set<std::string> _channels;

public:
    Client(int fd, const std::string &hostname, int port);
    ~Client();

    // Getters
    int                getFd() const;
    const std::string &getHostname() const;
    int                getPort() const;
    const std::string &getNickname() const;
    const std::string &getUsername() const;
    const std::string &getRealname() const;
    std::string        getPrefix() const;
    bool               hasGivenPassword() const;
    bool               isRegistered() const;
    const std::string &getReadBuffer() const;
    const std::string &getWriteBuffer() const;
    const std::set<std::string> &getChannels() const;

    // Setters
    void setNickname(const std::string &nickname);
    void setUsername(const std::string &username);
    void setRealname(const std::string &realname);
    void setPassOK(bool ok);
    void setRegistered(bool reg);

    // Buffer Operations
    void appendReadBuffer(const std::string &data);
    void appendWriteBuffer(const std::string &data);
    bool hasCompleteLine() const;
    std::string extractLine();
    void eraseWriteBuffer(size_t len);

    // Channel Tracking
    void joinChannel(const std::string &chan);
    void leaveChannel(const std::string &chan);
    bool isInChannel(const std::string &chan) const;
};

#endif
