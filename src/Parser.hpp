#ifndef PARSER_HPP
#define PARSER_HPP

#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <sstream>

struct CommandMessage {
    std::string              prefix;
    std::string              command;
    std::vector<std::string> params;
    bool                     isValid;

    CommandMessage() : isValid(false) {}
};

class Parser {
public:
    static CommandMessage parse(const std::string &rawLine);
    static std::string    toUpper(const std::string &str);
    static std::string    trim(const std::string &str);
};

#endif
