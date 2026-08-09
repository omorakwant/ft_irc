#include "Parser.hpp"

std::string Parser::toUpper(const std::string &str) {
    std::string result = str;
    for (size_t i = 0; i < result.length(); ++i) {
        result[i] = std::toupper(static_cast<unsigned char>(result[i]));
    }
    return result;
}

std::string Parser::trim(const std::string &str) {
    size_t first = str.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\r\n");
    return str.substr(first, (last - first + 1));
}

CommandMessage Parser::parse(const std::string &rawLine) {
    CommandMessage msg;
    std::string line = trim(rawLine);
    if (line.empty()) {
        return msg;
    }

    size_t idx = 0;
    size_t len = line.length();

    // 1. Check for prefix
    if (line[0] == ':') {
        size_t spacePos = line.find(' ');
        if (spacePos != std::string::npos) {
            msg.prefix = line.substr(1, spacePos - 1);
            idx = spacePos + 1;
        } else {
            return msg; // Invalid line format
        }
    }

    // Skip leading spaces
    while (idx < len && line[idx] == ' ') {
        idx++;
    }

    if (idx >= len) return msg;

    // 2. Extract command
    size_t cmdEnd = line.find(' ', idx);
    if (cmdEnd == std::string::npos) {
        msg.command = toUpper(line.substr(idx));
        msg.isValid = true;
        return msg;
    }

    msg.command = toUpper(line.substr(idx, cmdEnd - idx));
    idx = cmdEnd + 1;

    // 3. Extract parameters
    while (idx < len) {
        // Skip spaces
        while (idx < len && line[idx] == ' ') {
            idx++;
        }
        if (idx >= len) break;

        // Check if trailing parameter starts with ':'
        if (line[idx] == ':') {
            msg.params.push_back(line.substr(idx + 1));
            break;
        }

        size_t nextSpace = line.find(' ', idx);
        if (nextSpace == std::string::npos) {
            msg.params.push_back(line.substr(idx));
            break;
        } else {
            msg.params.push_back(line.substr(idx, nextSpace - idx));
            idx = nextSpace + 1;
        }
    }

    msg.isValid = true;
    return msg;
}
