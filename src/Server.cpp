#include "Server.hpp"

volatile sig_atomic_t g_running = 1;

static void handleSignal(int sig) {
    (void)sig;
    g_running = 0;
}

Server::Server(int port, const std::string &password)
    : _port(port), _password(password), _listenFd(-1) {
    signal(SIGINT, handleSignal);
    signal(SIGQUIT, handleSignal);
    signal(SIGTERM, handleSignal);
    signal(SIGPIPE, SIG_IGN);
}

Server::~Server() {
    // Delete all channels
    for (std::map<std::string, Channel*>::iterator it = _channels.begin(); it != _channels.end(); ++it) {
        delete it->second;
    }
    _channels.clear();

    // Delete all clients & close sockets
    for (std::map<int, Client*>::iterator it = _clients.begin(); it != _clients.end(); ++it) {
        close(it->first);
        delete it->second;
    }
    _clients.clear();

    if (_listenFd != -1) {
        close(_listenFd);
    }
}

void Server::initSocket() {
    _listenFd = socket(AF_INET, SOCK_STREAM, 0);
    if (_listenFd < 0) {
        throw std::runtime_error("Failed to create listening socket");
    }

    int opt = 1;
    if (setsockopt(_listenFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        close(_listenFd);
        throw std::runtime_error("Failed to set SO_REUSEADDR");
    }

    if (fcntl(_listenFd, F_SETFL, O_NONBLOCK) < 0) {
        close(_listenFd);
        throw std::runtime_error("Failed to set O_NONBLOCK on listening socket");
    }

    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(_port);

    if (bind(_listenFd, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        close(_listenFd);
        throw std::runtime_error("Failed to bind socket to port");
    }

    if (listen(_listenFd, SOMAXCONN) < 0) {
        close(_listenFd);
        throw std::runtime_error("Failed to listen on socket");
    }

    struct pollfd pfd;
    pfd.fd = _listenFd;
    pfd.events = POLLIN;
    pfd.revents = 0;
    _pollFds.push_back(pfd);

    struct pollfd pfdStdin;
    pfdStdin.fd = STDIN_FILENO;
    pfdStdin.events = POLLIN;
    pfdStdin.revents = 0;
    _pollFds.push_back(pfdStdin);

    std::cout << "[Server] Listening on port " << _port << std::endl;
}

void Server::run() {
    initSocket();

    while (g_running) {
        int pollCount = poll(&_pollFds[0], _pollFds.size(), -1);
        if (pollCount < 0) {
            if (errno == EINTR) break;
            std::cerr << "[Server] poll error: " << std::strerror(errno) << std::endl;
            break;
        }

        for (size_t i = 0; i < _pollFds.size(); ++i) {
            if (_pollFds[i].revents == 0) continue;

            int currentFd = _pollFds[i].fd;

            if (currentFd == STDIN_FILENO) {
                if (_pollFds[i].revents & (POLLIN | POLLHUP | POLLERR)) {
                    char buffer[512];
                    ssize_t bytesRead = read(STDIN_FILENO, buffer, sizeof(buffer));
                    if (bytesRead <= 0) {
                        std::cout << "\n[Server] Ctrl+D / EOF received. Shutting down server..." << std::endl;
                        g_running = 0;
                        break;
                    }
                    for (ssize_t b = 0; b < bytesRead; ++b) {
                        if (buffer[b] == 4) { // Ctrl+D ASCII control character (EOT)
                            std::cout << "\n[Server] Ctrl+D received. Shutting down server..." << std::endl;
                            g_running = 0;
                            break;
                        }
                    }
                }
            } else if (currentFd == _listenFd) {
                if (_pollFds[i].revents & POLLIN) {
                    acceptNewClient();
                }
            } else {
                if (_pollFds[i].revents & (POLLHUP | POLLERR | POLLNVAL)) {
                    removeClient(currentFd, "Client Connection Lost");
                    --i; // Adjust index after vector removal
                    continue;
                }
                if (_pollFds[i].revents & POLLIN) {
                    handleClientRead(currentFd);
                    // Check if client was removed during read
                    if (_clients.find(currentFd) == _clients.end()) {
                        --i;
                        continue;
                    }
                }
                if (_pollFds[i].revents & POLLOUT) {
                    handleClientWrite(currentFd);
                }
            }
        }
    }
}

void Server::acceptNewClient() {
    struct sockaddr_in clientAddr;
    socklen_t addrLen = sizeof(clientAddr);
    int clientFd = accept(_listenFd, (struct sockaddr*)&clientAddr, &addrLen);
    if (clientFd < 0) {
        if (errno != EAGAIN && errno != EWOULDBLOCK) {
            std::cerr << "[Server] accept error: " << std::strerror(errno) << std::endl;
        }
        return;
    }

    if (fcntl(clientFd, F_SETFL, O_NONBLOCK) < 0) {
        close(clientFd);
        return;
    }

    std::string clientIp = inet_ntoa(clientAddr.sin_addr);
    int clientPort = ntohs(clientAddr.sin_port);

    Client *client = new Client(clientFd, clientIp, clientPort);
    _clients[clientFd] = client;

    struct pollfd pfd;
    pfd.fd = clientFd;
    pfd.events = POLLIN | POLLOUT;
    pfd.revents = 0;
    _pollFds.push_back(pfd);

    std::cout << "[Server] New client connected from " << clientIp << ":" << clientPort << " (fd: " << clientFd << ")" << std::endl;
}

void Server::handleClientRead(int clientFd) {
    char buffer[1024];
    ssize_t bytesRead = recv(clientFd, buffer, sizeof(buffer) - 1, 0);

    if (bytesRead <= 0) {
        if (bytesRead == 0 || (errno != EAGAIN && errno != EWOULDBLOCK)) {
            removeClient(clientFd, "Client disconnected");
        }
        return;
    }

    buffer[bytesRead] = '\0';
    std::map<int, Client*>::iterator it = _clients.find(clientFd);
    if (it == _clients.end()) return;

    Client *client = it->second;
    client->appendReadBuffer(std::string(buffer, bytesRead));

    while (client->hasCompleteLine()) {
        std::string line = client->extractLine();
        processCommand(client, line);
        // If processing the command resulted in removing the client, stop processing
        if (_clients.find(clientFd) == _clients.end()) break;
    }
}

void Server::handleClientWrite(int clientFd) {
    std::map<int, Client*>::iterator it = _clients.find(clientFd);
    if (it == _clients.end()) return;

    Client *client = it->second;
    const std::string &wb = client->getWriteBuffer();
    if (wb.empty()) return;

    ssize_t bytesSent = send(clientFd, wb.c_str(), wb.length(), 0);
    if (bytesSent > 0) {
        client->eraseWriteBuffer(bytesSent);
    } else if (bytesSent < 0 && (errno != EAGAIN && errno != EWOULDBLOCK)) {
        removeClient(clientFd, "Write error");
    }
}

void Server::removeClient(int clientFd, const std::string &quitReason) {
    std::map<int, Client*>::iterator it = _clients.find(clientFd);
    if (it == _clients.end()) return;

    Client *client = it->second;
    std::cout << "[Server] Client disconnected (fd: " << clientFd << ", nick: " << client->getNickname() << ")" << std::endl;

    // Remove client from all joined channels
    std::set<std::string> joinedChans = client->getChannels();
    for (std::set<std::string>::iterator cit = joinedChans.begin(); cit != joinedChans.end(); ++cit) {
        Channel *chan = getChannelByName(*cit);
        if (chan) {
            std::string partMsg = ":" + client->getPrefix() + " QUIT :" + quitReason;
            chan->broadcast(partMsg, client);
            chan->removeMember(client);
            if (chan->isEmpty()) {
                _channels.erase(chan->getName());
                delete chan;
            }
        }
    }

    // Remove from poll vector
    for (size_t i = 0; i < _pollFds.size(); ++i) {
        if (_pollFds[i].fd == clientFd) {
            _pollFds.erase(_pollFds.begin() + i);
            break;
        }
    }

    close(clientFd);
    _clients.erase(it);
    delete client;
}

void Server::sendReply(Client *client, const std::string &reply) {
    if (!client) return;
    std::string fullMsg = ":" SERVER_NAME " " + reply + "\r\n";
    client->appendWriteBuffer(fullMsg);
}

Client* Server::getClientByNick(const std::string &nick) const {
    for (std::map<int, Client*>::const_iterator it = _clients.begin(); it != _clients.end(); ++it) {
        if (Parser::toUpper(it->second->getNickname()) == Parser::toUpper(nick)) {
            return it->second;
        }
    }
    return NULL;
}

Channel* Server::getChannelByName(const std::string &name) const {
    std::string upperName = Parser::toUpper(name);
    for (std::map<std::string, Channel*>::const_iterator it = _channels.begin(); it != _channels.end(); ++it) {
        if (Parser::toUpper(it->first) == upperName) {
            return it->second;
        }
    }
    return NULL;
}

void Server::checkRegistration(Client *client) {
    if (!client->isRegistered() && client->hasGivenPassword() &&
        client->getNickname() != "*" && !client->getUsername().empty()) {
        client->setRegistered(true);
        sendReply(client, RPL_WELCOME(client->getNickname(), client->getUsername(), client->getHostname()));
        sendReply(client, RPL_YOURHOST(client->getNickname()));
        sendReply(client, RPL_CREATED(client->getNickname()));
        sendReply(client, RPL_MYINFO(client->getNickname()));
        std::cout << "[Server] Client registered successfully: " << client->getPrefix() << std::endl;
    }
}

void Server::processCommand(Client *client, const std::string &rawLine) {
    CommandMessage msg = Parser::parse(rawLine);
    if (!msg.isValid || msg.command.empty()) return;

    std::string cmd = msg.command;

    if (cmd == "PASS") {
        handlePass(client, msg);
    } else if (cmd == "NICK") {
        handleNick(client, msg);
    } else if (cmd == "USER") {
        handleUser(client, msg);
    } else if (cmd == "PING") {
        handlePing(client, msg);
    } else if (cmd == "PONG") {
        handlePong(client, msg);
    } else if (cmd == "QUIT") {
        handleQuit(client, msg);
    } else {
        if (!client->isRegistered()) {
            sendReply(client, ERR_NOTREGISTERED(client->getNickname()));
            return;
        }
        if (cmd == "JOIN") {
            handleJoin(client, msg);
        } else if (cmd == "PART") {
            handlePart(client, msg);
        } else if (cmd == "PRIVMSG") {
            handlePrivmsg(client, msg);
        } else if (cmd == "NOTICE") {
            handleNotice(client, msg);
        } else if (cmd == "KICK") {
            handleKick(client, msg);
        } else if (cmd == "INVITE") {
            handleInvite(client, msg);
        } else if (cmd == "TOPIC") {
            handleTopic(client, msg);
        } else if (cmd == "MODE") {
            handleMode(client, msg);
        } else {
            sendReply(client, ERR_UNKNOWNCOMMAND(client->getNickname(), cmd));
        }
    }
}

void Server::handlePass(Client *client, const CommandMessage &msg) {
    if (client->isRegistered()) {
        sendReply(client, ERR_ALREADYREGISTRED(client->getNickname()));
        return;
    }
    if (msg.params.empty()) {
        sendReply(client, ERR_NEEDMOREPARAMS(client->getNickname(), "PASS"));
        return;
    }
    if (msg.params[0] == _password) {
        client->setPassOK(true);
    } else {
        sendReply(client, ERR_PASSWDMISMATCH(client->getNickname()));
    }
}

void Server::handleNick(Client *client, const CommandMessage &msg) {
    if (msg.params.empty()) {
        sendReply(client, ERR_NONICKNAMEGIVEN(client->getNickname()));
        return;
    }

    std::string newNick = msg.params[0];

    // Check invalid characters
    if (newNick.find_first_of(" ,*?!@.#$") != std::string::npos || newNick.empty()) {
        sendReply(client, ERR_ERRONEUSNICKNAME(client->getNickname(), newNick));
        return;
    }

    Client *existing = getClientByNick(newNick);
    if (existing && existing != client) {
        sendReply(client, ERR_NICKNAMEINUSE(client->getNickname(), newNick));
        return;
    }

    std::string oldPrefix = client->getPrefix();
    std::string oldNick = client->getNickname();
    client->setNickname(newNick);

    if (client->isRegistered()) {
        std::string nickMsg = ":" + oldPrefix + " NICK :" + newNick + "\r\n";
        client->appendWriteBuffer(nickMsg);
        
        // Notify all channels the user is in
        std::set<std::string> joinedChans = client->getChannels();
        for (std::set<std::string>::iterator it = joinedChans.begin(); it != joinedChans.end(); ++it) {
            Channel *chan = getChannelByName(*it);
            if (chan) {
                chan->broadcast(":" + oldPrefix + " NICK :" + newNick, client);
            }
        }
    } else {
        checkRegistration(client);
    }
}

void Server::handleUser(Client *client, const CommandMessage &msg) {
    if (client->isRegistered()) {
        sendReply(client, ERR_ALREADYREGISTRED(client->getNickname()));
        return;
    }
    if (msg.params.size() < 4) {
        sendReply(client, ERR_NEEDMOREPARAMS(client->getNickname(), "USER"));
        return;
    }

    client->setUsername(msg.params[0]);
    client->setRealname(msg.params[3]);
    checkRegistration(client);
}

void Server::handlePing(Client *client, const CommandMessage &msg) {
    if (msg.params.empty()) {
        sendReply(client, ERR_NEEDMOREPARAMS(client->getNickname(), "PING"));
        return;
    }
    std::string pongMsg = ":" SERVER_NAME " PONG " SERVER_NAME " :" + msg.params[0] + "\r\n";
    client->appendWriteBuffer(pongMsg);
}

void Server::handlePong(Client *client, const CommandMessage &msg) {
    (void)client;
    (void)msg;
}

void Server::handleQuit(Client *client, const CommandMessage &msg) {
    std::string reason = msg.params.empty() ? "Client Quit" : msg.params[0];
    removeClient(client->getFd(), reason);
}

static std::vector<std::string> splitByComma(const std::string &str) {
    std::vector<std::string> tokens;
    std::stringstream ss(str);
    std::string token;
    while (std::getline(ss, token, ',')) {
        if (!token.empty()) {
            tokens.push_back(token);
        }
    }
    return tokens;
}

void Server::handleJoin(Client *client, const CommandMessage &msg) {
    if (msg.params.empty()) {
        sendReply(client, ERR_NEEDMOREPARAMS(client->getNickname(), "JOIN"));
        return;
    }

    std::vector<std::string> chanList = splitByComma(msg.params[0]);
    std::vector<std::string> keyList;
    if (msg.params.size() > 1) {
        keyList = splitByComma(msg.params[1]);
    }

    for (size_t i = 0; i < chanList.size(); ++i) {
        std::string chanName = chanList[i];
        std::string chanKey = (i < keyList.size()) ? keyList[i] : "";

        if (chanName[0] != '#' && chanName[0] != '&') {
            sendReply(client, ERR_NOSUCHCHANNEL(client->getNickname(), chanName));
            continue;
        }

        Channel *chan = getChannelByName(chanName);

        if (!chan) {
            chan = new Channel(chanName, client);
            _channels[chanName] = chan;
        } else {
            if (chan->isMember(client)) continue;

            if (chan->getModeI() && !chan->isInvited(client)) {
                sendReply(client, ERR_INVITEONLYCHAN(client->getNickname(), chanName));
                continue;
            }
            if (chan->getModeK() && chan->getKey() != chanKey) {
                sendReply(client, ERR_BADCHANNELKEY(client->getNickname(), chanName));
                continue;
            }
            if (chan->getModeL() && chan->getMemberCount() >= chan->getLimit()) {
                sendReply(client, ERR_CHANNELISFULL(client->getNickname(), chanName));
                continue;
            }

            chan->addMember(client);
        }

        std::string joinMsg = ":" + client->getPrefix() + " JOIN :" + chanName;
        chan->broadcast(joinMsg);

        if (!chan->getTopic().empty()) {
            sendReply(client, RPL_TOPIC(client->getNickname(), chanName, chan->getTopic()));
            std::stringstream ss;
            ss << chan->getTopicTime();
            sendReply(client, RPL_TOPICWHOTIME(client->getNickname(), chanName, chan->getTopicSetter(), ss.str()));
        } else {
            sendReply(client, RPL_NOTOPIC(client->getNickname(), chanName));
        }

        sendReply(client, RPL_NAMREPLY(client->getNickname(), "=", chanName, chan->getNamesList()));
        sendReply(client, RPL_ENDOFNAMES(client->getNickname(), chanName));
    }
}

void Server::handlePart(Client *client, const CommandMessage &msg) {
    if (msg.params.empty()) {
        sendReply(client, ERR_NEEDMOREPARAMS(client->getNickname(), "PART"));
        return;
    }

    std::vector<std::string> chanList = splitByComma(msg.params[0]);
    std::string reason = (msg.params.size() > 1) ? msg.params[1] : "";

    for (size_t i = 0; i < chanList.size(); ++i) {
        std::string chanName = chanList[i];
        Channel *chan = getChannelByName(chanName);

        if (!chan) {
            sendReply(client, ERR_NOSUCHCHANNEL(client->getNickname(), chanName));
            continue;
        }

        if (!chan->isMember(client)) {
            sendReply(client, ERR_NOTONCHANNEL(client->getNickname(), chanName));
            continue;
        }

        std::string partMsg = ":" + client->getPrefix() + " PART " + chanName;
        if (!reason.empty()) partMsg += " :" + reason;

        chan->broadcast(partMsg);
        chan->removeMember(client);

        if (chan->isEmpty()) {
            _channels.erase(chan->getName());
            delete chan;
        }
    }
}

void Server::handlePrivmsg(Client *client, const CommandMessage &msg) {
    if (msg.params.empty()) {
        sendReply(client, ERR_NORECIPIENT(client->getNickname(), "PRIVMSG"));
        return;
    }
    if (msg.params.size() < 2 || msg.params[1].empty()) {
        sendReply(client, ERR_NOTEXTTOSEND(client->getNickname()));
        return;
    }

    std::string target = msg.params[0];
    std::string text = msg.params[1];

    if (target[0] == '#' || target[0] == '&') {
        Channel *chan = getChannelByName(target);
        if (!chan) {
            sendReply(client, ERR_NOSUCHCHANNEL(client->getNickname(), target));
            return;
        }
        if (!chan->isMember(client)) {
            sendReply(client, ERR_CANNOTSENDTOCHAN(client->getNickname(), target));
            return;
        }
        std::string msgOut = ":" + client->getPrefix() + " PRIVMSG " + target + " :" + text;
        chan->broadcast(msgOut, client);
    } else {
        Client *targetClient = getClientByNick(target);
        if (!targetClient) {
            sendReply(client, ERR_NOSUCHNICK(client->getNickname(), target));
            return;
        }
        std::string msgOut = ":" + client->getPrefix() + " PRIVMSG " + target + " :" + text + "\r\n";
        targetClient->appendWriteBuffer(msgOut);
    }
}

void Server::handleNotice(Client *client, const CommandMessage &msg) {
    if (msg.params.size() < 2 || msg.params[1].empty()) return;

    std::string target = msg.params[0];
    std::string text = msg.params[1];

    if (target[0] == '#' || target[0] == '&') {
        Channel *chan = getChannelByName(target);
        if (chan && chan->isMember(client)) {
            std::string msgOut = ":" + client->getPrefix() + " NOTICE " + target + " :" + text;
            chan->broadcast(msgOut, client);
        }
    } else {
        Client *targetClient = getClientByNick(target);
        if (targetClient) {
            std::string msgOut = ":" + client->getPrefix() + " NOTICE " + target + " :" + text + "\r\n";
            targetClient->appendWriteBuffer(msgOut);
        }
    }
}

void Server::handleKick(Client *client, const CommandMessage &msg) {
    if (msg.params.size() < 2) {
        sendReply(client, ERR_NEEDMOREPARAMS(client->getNickname(), "KICK"));
        return;
    }

    std::string chanName = msg.params[0];
    std::string targetNick = msg.params[1];
    std::string reason = (msg.params.size() > 2) ? msg.params[2] : client->getNickname();

    Channel *chan = getChannelByName(chanName);
    if (!chan) {
        sendReply(client, ERR_NOSUCHCHANNEL(client->getNickname(), chanName));
        return;
    }

    if (!chan->isMember(client)) {
        sendReply(client, ERR_NOTONCHANNEL(client->getNickname(), chanName));
        return;
    }

    if (!chan->isOperator(client)) {
        sendReply(client, ERR_CHANOPRIVSNEEDED(client->getNickname(), chanName));
        return;
    }

    Client *targetClient = getClientByNick(targetNick);
    if (!targetClient || !chan->isMember(targetClient)) {
        sendReply(client, ERR_USERNOTINCHANNEL(client->getNickname(), targetNick, chanName));
        return;
    }

    std::string kickMsg = ":" + client->getPrefix() + " KICK " + chanName + " " + targetNick + " :" + reason;
    chan->broadcast(kickMsg);
    chan->removeMember(targetClient);

    if (chan->isEmpty()) {
        _channels.erase(chan->getName());
        delete chan;
    }
}

void Server::handleInvite(Client *client, const CommandMessage &msg) {
    if (msg.params.size() < 2) {
        sendReply(client, ERR_NEEDMOREPARAMS(client->getNickname(), "INVITE"));
        return;
    }

    std::string targetNick = msg.params[0];
    std::string chanName = msg.params[1];

    Channel *chan = getChannelByName(chanName);
    if (!chan) {
        sendReply(client, ERR_NOSUCHCHANNEL(client->getNickname(), chanName));
        return;
    }

    if (!chan->isMember(client)) {
        sendReply(client, ERR_NOTONCHANNEL(client->getNickname(), chanName));
        return;
    }

    if (chan->getModeI() && !chan->isOperator(client)) {
        sendReply(client, ERR_CHANOPRIVSNEEDED(client->getNickname(), chanName));
        return;
    }

    Client *targetClient = getClientByNick(targetNick);
    if (!targetClient) {
        sendReply(client, ERR_NOSUCHNICK(client->getNickname(), targetNick));
        return;
    }

    if (chan->isMember(targetClient)) {
        sendReply(client, ERR_USERONCHANNEL(client->getNickname(), targetNick, chanName));
        return;
    }

    chan->addInvite(targetClient);
    sendReply(client, RPL_INVITING(client->getNickname(), targetNick, chanName));

    std::string invMsg = ":" + client->getPrefix() + " INVITE " + targetNick + " :" + chanName + "\r\n";
    targetClient->appendWriteBuffer(invMsg);
}

void Server::handleTopic(Client *client, const CommandMessage &msg) {
    if (msg.params.empty()) {
        sendReply(client, ERR_NEEDMOREPARAMS(client->getNickname(), "TOPIC"));
        return;
    }

    std::string chanName = msg.params[0];
    Channel *chan = getChannelByName(chanName);

    if (!chan) {
        sendReply(client, ERR_NOSUCHCHANNEL(client->getNickname(), chanName));
        return;
    }

    if (!chan->isMember(client)) {
        sendReply(client, ERR_NOTONCHANNEL(client->getNickname(), chanName));
        return;
    }

    if (msg.params.size() == 1) {
        if (chan->getTopic().empty()) {
            sendReply(client, RPL_NOTOPIC(client->getNickname(), chanName));
        } else {
            sendReply(client, RPL_TOPIC(client->getNickname(), chanName, chan->getTopic()));
            std::stringstream ss;
            ss << chan->getTopicTime();
            sendReply(client, RPL_TOPICWHOTIME(client->getNickname(), chanName, chan->getTopicSetter(), ss.str()));
        }
        return;
    }

    // Set topic
    std::string newTopic = msg.params[1];
    if (chan->getModeT() && !chan->isOperator(client)) {
        sendReply(client, ERR_CHANOPRIVSNEEDED(client->getNickname(), chanName));
        return;
    }

    chan->setTopic(newTopic, client->getNickname());
    std::string topicMsg = ":" + client->getPrefix() + " TOPIC " + chanName + " :" + newTopic;
    chan->broadcast(topicMsg);
}

void Server::handleMode(Client *client, const CommandMessage &msg) {
    if (msg.params.empty()) {
        sendReply(client, ERR_NEEDMOREPARAMS(client->getNickname(), "MODE"));
        return;
    }

    std::string target = msg.params[0];

    // If target is user nick
    if (target[0] != '#' && target[0] != '&') {
        if (target == client->getNickname()) {
            if (msg.params.size() == 1) {
                sendReply(client, "221 " + client->getNickname() + " +i");
            }
        } else {
            sendReply(client, ERR_USERSDONTMATCH(client->getNickname()));
        }
        return;
    }

    Channel *chan = getChannelByName(target);
    if (!chan) {
        sendReply(client, ERR_NOSUCHCHANNEL(client->getNickname(), target));
        return;
    }

    if (msg.params.size() == 1) {
        sendReply(client, RPL_CHANNELMODEIS(client->getNickname(), chan->getName(), chan->getModesString(), chan->getModeParamsString()));
        return;
    }

    if (!chan->isOperator(client)) {
        sendReply(client, ERR_CHANOPRIVSNEEDED(client->getNickname(), chan->getName()));
        return;
    }

    std::string modeString = msg.params[1];
    size_t paramIdx = 2;
    bool adding = true;

    std::string appliedModes = "";
    std::string appliedParams = "";

    for (size_t i = 0; i < modeString.length(); ++i) {
        char c = modeString[i];

        if (c == '+') {
            adding = true;
        } else if (c == '-') {
            adding = false;
        } else if (c == 'i') {
            chan->setModeI(adding);
            appliedModes += (adding ? "+i" : "-i");
        } else if (c == 't') {
            chan->setModeT(adding);
            appliedModes += (adding ? "+t" : "-t");
        } else if (c == 'k') {
            if (adding) {
                if (paramIdx < msg.params.size()) {
                    std::string key = msg.params[paramIdx++];
                    chan->setKey(key);
                    chan->setModeK(true);
                    appliedModes += "+k";
                    appliedParams += (appliedParams.empty() ? "" : " ") + key;
                } else {
                    sendReply(client, ERR_NEEDMOREPARAMS(client->getNickname(), "MODE"));
                }
            } else {
                chan->setKey("");
                chan->setModeK(false);
                appliedModes += "-k";
            }
        } else if (c == 'o') {
            if (paramIdx < msg.params.size()) {
                std::string targetNick = msg.params[paramIdx++];
                Client *targetClient = getClientByNick(targetNick);
                if (!targetClient || !chan->isMember(targetClient)) {
                    sendReply(client, ERR_USERNOTINCHANNEL(client->getNickname(), targetNick, chan->getName()));
                } else {
                    if (adding) {
                        chan->addOperator(targetClient);
                        appliedModes += "+o";
                    } else {
                        chan->removeOperator(targetClient);
                        appliedModes += "-o";
                    }
                    appliedParams += (appliedParams.empty() ? "" : " ") + targetNick;
                }
            } else {
                sendReply(client, ERR_NEEDMOREPARAMS(client->getNickname(), "MODE"));
            }
        } else if (c == 'l') {
            if (adding) {
                if (paramIdx < msg.params.size()) {
                    std::string limitStr = msg.params[paramIdx++];
                    int limitVal = std::atoi(limitStr.c_str());
                    if (limitVal > 0) {
                        chan->setLimit(static_cast<size_t>(limitVal));
                        chan->setModeL(true);
                        appliedModes += "+l";
                        appliedParams += (appliedParams.empty() ? "" : " ") + limitStr;
                    }
                } else {
                    sendReply(client, ERR_NEEDMOREPARAMS(client->getNickname(), "MODE"));
                }
            } else {
                chan->setLimit(0);
                chan->setModeL(false);
                appliedModes += "-l";
            }
        } else {
            std::string modeCharStr(1, c);
            sendReply(client, ERR_UNKNOWNMODE(client->getNickname(), modeCharStr));
        }
    }

    if (!appliedModes.empty()) {
        std::string modeMsg = ":" + client->getPrefix() + " MODE " + chan->getName() + " " + appliedModes;
        if (!appliedParams.empty()) {
            modeMsg += " " + appliedParams;
        }
        chan->broadcast(modeMsg);
    }
}
