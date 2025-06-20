#include "utils.hpp"
#include <limits.h>
#include "Logger.hpp"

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

std::string trim(const std::string& s, const char* charset) {
    std::string::size_type start = s.find_first_not_of(charset);
    std::string::size_type end = s.find_last_not_of(charset);
    return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
}

std::string trim(const std::string& s, const std::string& charset) {
    std::string::size_type start = s.find_first_not_of(charset);
    std::string::size_type end = s.find_last_not_of(charset);
    return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
}

std::string lowerStr(const std::string& s)
{
    std::string result = s;
    for (std::string::size_type i = 0; i < result.length(); ++i) {
        result[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(result[i])));
    }
    return result;
}

std::string upperStr(const std::string& s)
{
    std::string result = s;
    for (std::string::size_type i = 0; i < result.length(); ++i) {
        result[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(result[i])));
    }
    return result;
}

bool wholeWordMatch(const std::string& list, const std::string& word)
{
    if (word.empty())
        return false;

    std::istringstream iss(list);
    std::string token;
    while (iss >> token) {
        if (token == word)
            return true;
    }
    return false;
}

bool checkIntPort(const long value)
{
    if(value <= LONG_LONG_MAX && value >= LONG_LONG_MIN)
    {
        if(value < 0 || value > 65535)
         return false;
        else 
            return true;
    }
    else
    {
        return false;   
    }
}

std::string concatenateURL(const std::string& url1, const std::string& url2) {
    Logger::log(LOG_TRACE) << "url1: " << url1 << "; url2: " << url2;
    if (url1.empty()) return url2;
    if (url2.empty()) return url1;
    if (url1[url1.size() - 1] == '/' && url2[0] == '/') {
        return url1 + url2.substr(1);
    }
    if (url1[url1.size() - 1] == '/' && url2[0] != '/') {
        return url1 + "/" + url2;
    }
    return url1 + url2;
}