#ifndef CHANNEL_HPP
#define CHANNEL_HPP

#include <string>
#include <set>
#include <vector>
#include <ctime>
#include <sstream>
#include <iostream>
#include "Client.hpp"

class Channel {
private:
    std::string         _name;
    std::string         _topic;
    std::string         _topicSetter;
    time_t              _topicTime;
    std::string         _key;
    size_t              _limit;

    bool                _modeI; // Invite-only
    bool                _modeT; // Topic op-only
    bool                _modeK; // Key required
    bool                _modeL; // Limit enforced

    std::set<Client*>   _members;
    std::set<Client*>   _operators;
    std::set<Client*>   _invited;

public:
    Channel(const std::string &name, Client *creator);
    ~Channel();

    // Getters
    const std::string &getName() const;
    const std::string &getTopic() const;
    const std::string &getTopicSetter() const;
    time_t             getTopicTime() const;
    const std::string &getKey() const;
    size_t             getLimit() const;

    bool getModeI() const;
    bool getModeT() const;
    bool getModeK() const;
    bool getModeL() const;

    size_t getMemberCount() const;
    const std::set<Client*> &getMembers() const;
    const std::set<Client*> &getOperators() const;

    // Setters
    void setTopic(const std::string &topic, const std::string &setter);
    void setKey(const std::string &key);
    void setLimit(size_t limit);

    void setModeI(bool val);
    void setModeT(bool val);
    void setModeK(bool val);
    void setModeL(bool val);

    // Membership & Operators
    void addMember(Client *client);
    void removeMember(Client *client);
    bool isMember(Client *client) const;

    void addOperator(Client *client);
    void removeOperator(Client *client);
    bool isOperator(Client *client) const;

    void addInvite(Client *client);
    void removeInvite(Client *client);
    bool isInvited(Client *client) const;

    // Messaging & Utilities
    void broadcast(const std::string &message, Client *exceptClient = NULL);
    std::string getModesString() const;
    std::string getModeParamsString() const;
    std::string getNamesList() const;
    bool isEmpty() const;
};

#endif
