#include "Channel.hpp"

Channel::Channel(const std::string &name, Client *creator)
    : _name(name), _topic(""), _topicSetter(""), _topicTime(0), _key(""), _limit(0),
      _modeI(false), _modeT(true), _modeK(false), _modeL(false) {
    if (creator) {
        addMember(creator);
        addOperator(creator);
    }
}

Channel::~Channel() {}

const std::string &Channel::getName() const { return _name; }
const std::string &Channel::getTopic() const { return _topic; }
const std::string &Channel::getTopicSetter() const { return _topicSetter; }
time_t Channel::getTopicTime() const { return _topicTime; }
const std::string &Channel::getKey() const { return _key; }
size_t Channel::getLimit() const { return _limit; }

bool Channel::getModeI() const { return _modeI; }
bool Channel::getModeT() const { return _modeT; }
bool Channel::getModeK() const { return _modeK; }
bool Channel::getModeL() const { return _modeL; }

size_t Channel::getMemberCount() const { return _members.size(); }
const std::set<Client*> &Channel::getMembers() const { return _members; }
const std::set<Client*> &Channel::getOperators() const { return _operators; }

void Channel::setTopic(const std::string &topic, const std::string &setter) {
    _topic = topic;
    _topicSetter = setter;
    _topicTime = std::time(NULL);
}

void Channel::setKey(const std::string &key) {
    _key = key;
}

void Channel::setLimit(size_t limit) {
    _limit = limit;
}

void Channel::setModeI(bool val) { _modeI = val; }
void Channel::setModeT(bool val) { _modeT = val; }
void Channel::setModeK(bool val) { _modeK = val; }
void Channel::setModeL(bool val) { _modeL = val; }

void Channel::addMember(Client *client) {
    if (client) {
        _members.insert(client);
        client->joinChannel(_name);
    }
}

void Channel::removeMember(Client *client) {
    if (client) {
        _members.erase(client);
        _operators.erase(client);
        _invited.erase(client);
        client->leaveChannel(_name);
    }
}

bool Channel::isMember(Client *client) const {
    return _members.find(client) != _members.end();
}

void Channel::addOperator(Client *client) {
    if (client && isMember(client)) {
        _operators.insert(client);
    }
}

void Channel::removeOperator(Client *client) {
    if (client) {
        _operators.erase(client);
    }
}

bool Channel::isOperator(Client *client) const {
    return _operators.find(client) != _operators.end();
}

void Channel::addInvite(Client *client) {
    if (client) {
        _invited.insert(client);
    }
}

void Channel::removeInvite(Client *client) {
    if (client) {
        _invited.erase(client);
    }
}

bool Channel::isInvited(Client *client) const {
    return _invited.find(client) != _invited.end();
}

void Channel::broadcast(const std::string &message, Client *exceptClient) {
    std::string formattedMsg = message + "\r\n";
    for (std::set<Client*>::iterator it = _members.begin(); it != _members.end(); ++it) {
        if (*it != exceptClient) {
            (*it)->appendWriteBuffer(formattedMsg);
        }
    }
}

std::string Channel::getModesString() const {
    std::string modes = "+";
    if (_modeI) modes += "i";
    if (_modeT) modes += "t";
    if (_modeK) modes += "k";
    if (_modeL) modes += "l";
    if (modes == "+") return "";
    return modes;
}

std::string Channel::getModeParamsString() const {
    std::string params = "";
    if (_modeK) {
        if (!params.empty()) params += " ";
        params += _key;
    }
    if (_modeL) {
        if (!params.empty()) params += " ";
        std::stringstream ss;
        ss << _limit;
        params += ss.str();
    }
    return params;
}

std::string Channel::getNamesList() const {
    std::string names = "";
    for (std::set<Client*>::const_iterator it = _members.begin(); it != _members.end(); ++it) {
        if (!names.empty()) names += " ";
        if (isOperator(*it)) {
            names += "@";
        }
        names += (*it)->getNickname();
    }
    return names;
}

bool Channel::isEmpty() const {
    return _members.empty();
}
