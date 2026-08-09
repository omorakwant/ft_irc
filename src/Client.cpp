#include "Client.hpp"

Client::Client(int fd, const std::string &hostname, int port)
    : _fd(fd), _hostname(hostname), _port(port), _nickname("*"), _username(""), _realname(""),
      _passOK(false), _registered(false) {}

Client::~Client() {}

int Client::getFd() const { return _fd; }
const std::string &Client::getHostname() const { return _hostname; }
int Client::getPort() const { return _port; }
const std::string &Client::getNickname() const { return _nickname; }
const std::string &Client::getUsername() const { return _username; }
const std::string &Client::getRealname() const { return _realname; }

std::string Client::getPrefix() const {
    std::string user = _username.empty() ? "unknown" : _username;
    std::string host = _hostname.empty() ? "127.0.0.1" : _hostname;
    return _nickname + "!" + user + "@" + host;
}

bool Client::hasGivenPassword() const { return _passOK; }
bool Client::isRegistered() const { return _registered; }
const std::string &Client::getReadBuffer() const { return _readBuffer; }
const std::string &Client::getWriteBuffer() const { return _writeBuffer; }
const std::set<std::string> &Client::getChannels() const { return _channels; }

void Client::setNickname(const std::string &nickname) { _nickname = nickname; }
void Client::setUsername(const std::string &username) { _username = username; }
void Client::setRealname(const std::string &realname) { _realname = realname; }
void Client::setPassOK(bool ok) { _passOK = ok; }
void Client::setRegistered(bool reg) { _registered = reg; }

void Client::appendReadBuffer(const std::string &data) { _readBuffer += data; }
void Client::appendWriteBuffer(const std::string &data) { _writeBuffer += data; }

bool Client::hasCompleteLine() const {
    return (_readBuffer.find("\r\n") != std::string::npos || _readBuffer.find("\n") != std::string::npos);
}

std::string Client::extractLine() {
    size_t pos = _readBuffer.find("\r\n");
    size_t delimLen = 2;
    if (pos == std::string::npos) {
        pos = _readBuffer.find("\n");
        delimLen = 1;
    }
    if (pos == std::string::npos) {
        return "";
    }
    std::string line = _readBuffer.substr(0, pos);
    _readBuffer.erase(0, pos + delimLen);
    return line;
}

void Client::eraseWriteBuffer(size_t len) {
    if (len >= _writeBuffer.length()) {
        _writeBuffer.clear();
    } else {
        _writeBuffer.erase(0, len);
    }
}

void Client::joinChannel(const std::string &chan) {
    _channels.insert(chan);
}

void Client::leaveChannel(const std::string &chan) {
    _channels.erase(chan);
}

bool Client::isInChannel(const std::string &chan) const {
    return _channels.find(chan) != _channels.end();
}
