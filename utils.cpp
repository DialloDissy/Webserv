#include "utils.hpp"

static bool isValidUriChar(char c) {
    return (std::isalnum(static_cast<unsigned char>(c)) ||
            c == '-' || c == '.' || c == '_' || c == '~' ||
            c == ':' || c == '/' || c == '?' || c == '#' ||
            c == '[' || c == ']' || c == '@' ||
            c == '!' || c == '$' || c == '&' || c == '\'' ||
            c == '(' || c == ')' || c == '*' || c == '+' ||
            c == ',' || c == ';' || c == '=');
}

// WARN: % is not handled
bool isValidURI(const std::string& uri) {

    for (std::string::const_iterator it = uri.begin(); it != uri.end(); ++it) {
        if (!isValidUriChar(*it))
            return false;
    }
    return true;
}