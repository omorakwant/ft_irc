#ifndef SERVER_HPP
#define SERVER_HPP

#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <cstring>
#include <cstdlib>
#include <cerrno>
#include <csignal>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>

#include "Client.hpp"
#include "Channel.hpp"
#include "Parser.hpp"
#include "NumericReplies.hpp"

class Server {
private:
    int                          _port;
    std::string                  _password;
    int                          _listenFd;
    std::vector<struct pollfd>   _pollFds;
    std::map<int, Client*>       _clients;
    std::map<std::string, Channel*> _channels;

    // Helper methods
    void initSocket();
    void acceptNewClient();
    void handleClientRead(int clientFd);
    void handleClientWrite(int clientFd);
    void removeClient(int clientFd, const std::string &quitReason = "Client Quit");

    // Command Dispatching
    void processCommand(Client *client, const std::string &rawLine);
    void checkRegistration(Client *client);
    void sendReply(Client *client, const std::string &reply);

    // Command Handlers
    void handlePass(Client *client, const CommandMessage &msg);
    void handleNick(Client *client, const CommandMessage &msg);
    void handleUser(Client *client, const CommandMessage &msg);
    void handlePing(Client *client, const CommandMessage &msg);
    void handlePong(Client *client, const CommandMessage &msg);
    void handleQuit(Client *client, const CommandMessage &msg);
    void handleJoin(Client *client, const CommandMessage &msg);
    void handlePart(Client *client, const CommandMessage &msg);
    void handlePrivmsg(Client *client, const CommandMessage &msg);
    void handleNotice(Client *client, const CommandMessage &msg);
    void handleKick(Client *client, const CommandMessage &msg);
    void handleInvite(Client *client, const CommandMessage &msg);
    void handleTopic(Client *client, const CommandMessage &msg);
    void handleMode(Client *client, const CommandMessage &msg);

    // Mode helper
    void applyChannelMode(Client *client, Channel *channel, char modeChar, bool adding, const std::string &param);

    // Client/Channel lookups
    Client*  getClientByNick(const std::string &nick) const;
    Channel* getChannelByName(const std::string &name) const;

public:
    Server(int port, const std::string &password);
    ~Server();

    void run();
};

#endif
