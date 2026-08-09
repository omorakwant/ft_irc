#ifndef NUMERICREPLIES_HPP
#define NUMERICREPLIES_HPP

#include <string>

// Server Info
#define SERVER_NAME "ft_irc"
#define SERVER_VER  "1.0"

// Command Responses (001 - 399)
#define RPL_WELCOME(nick, user, host) ("001 " + nick + " :Welcome to the Internet Relay Network " + nick + "!" + user + "@" + host)
#define RPL_YOURHOST(nick) ("002 " + nick + " :Your host is " SERVER_NAME ", running version " SERVER_VER)
#define RPL_CREATED(nick) ("003 " + nick + " :This server was created 2026-08-04")
#define RPL_MYINFO(nick) ("004 " + nick + " " SERVER_NAME " " SERVER_VER " o itkol")

#define RPL_CHANNELMODEIS(nick, channel, modes, params) ("324 " + nick + " " + channel + " " + modes + (params.empty() ? "" : " " + params))
#define RPL_NOTOPIC(nick, channel) ("331 " + nick + " " + channel + " :No topic is set")
#define RPL_TOPIC(nick, channel, topic) ("332 " + nick + " " + channel + " :" + topic)
#define RPL_TOPICWHOTIME(nick, channel, setter, time) ("333 " + nick + " " + channel + " " + setter + " " + time)
#define RPL_INVITING(nick, target, channel) ("341 " + nick + " " + target + " " + channel)
#define RPL_NAMREPLY(nick, symbol, channel, users) ("353 " + nick + " " + symbol + " " + channel + " :" + users)
#define RPL_ENDOFNAMES(nick, channel) ("366 " + nick + " " + channel + " :End of /NAMES list")

// Error Replies (400 - 599)
#define ERR_NOSUCHNICK(nick, target) ("401 " + nick + " " + target + " :No such nick/channel")
#define ERR_NOSUCHSERVER(nick, server) ("402 " + nick + " " + server + " :No such server")
#define ERR_NOSUCHCHANNEL(nick, channel) ("403 " + nick + " " + channel + " :No such channel")
#define ERR_CANNOTSENDTOCHAN(nick, channel) ("404 " + nick + " " + channel + " :Cannot send to channel")
#define ERR_TOOMANYCHANNELS(nick, channel) ("405 " + nick + " " + channel + " :You have joined too many channels")
#define ERR_NORECIPIENT(nick, cmd) ("411 " + nick + " :No recipient given (" + cmd + ")")
#define ERR_NOTEXTTOSEND(nick) ("412 " + nick + " :No text to send")
#define ERR_UNKNOWNCOMMAND(nick, cmd) ("421 " + nick + " " + cmd + " :Unknown command")
#define ERR_NONICKNAMEGIVEN(nick) ("431 " + nick + " :No nickname given")
#define ERR_ERRONEUSNICKNAME(nick, errnick) ("432 " + nick + " " + errnick + " :Erroneous nickname")
#define ERR_NICKNAMEINUSE(nick, errnick) ("433 " + nick + " " + errnick + " :Nickname is already in use")
#define ERR_USERNOTINCHANNEL(nick, target, channel) ("441 " + nick + " " + target + " " + channel + " :They aren't on that channel")
#define ERR_NOTONCHANNEL(nick, channel) ("442 " + nick + " " + channel + " :You're not on that channel")
#define ERR_USERONCHANNEL(nick, target, channel) ("443 " + nick + " " + target + " " + channel + " :is already on channel")
#define ERR_NOTREGISTERED(nick) ("451 " + nick + " :You have not registered")
#define ERR_NEEDMOREPARAMS(nick, cmd) ("461 " + nick + " " + cmd + " :Not enough parameters")
#define ERR_ALREADYREGISTRED(nick) ("462 " + nick + " :Unauthorized command (already registered)")
#define ERR_PASSWDMISMATCH(nick) ("464 " + nick + " :Password incorrect")
#define ERR_CHANNELISFULL(nick, channel) ("471 " + nick + " " + channel + " :Cannot join channel (+l)")
#define ERR_UNKNOWNMODE(nick, modechar) ("472 " + nick + " " + modechar + " :is unknown mode char to me")
#define ERR_INVITEONLYCHAN(nick, channel) ("473 " + nick + " " + channel + " :Cannot join channel (+i)")
#define ERR_BADCHANNELKEY(nick, channel) ("475 " + nick + " " + channel + " :Cannot join channel (+k)")
#define ERR_CHANOPRIVSNEEDED(nick, channel) ("482 " + nick + " " + channel + " :You're not channel operator")
#define ERR_USERSDONTMATCH(nick) ("502 " + nick + " :Cannot change mode for other users")

#endif