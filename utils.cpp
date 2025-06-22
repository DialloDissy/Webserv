#include "utils.hpp"
#include <limits.h>
#include "Logger.hpp"
#include <vector>
#include <sstream>

static bool isValidUriChar(char c) {
    return (std::isalnum(static_cast<unsigned char>(c)) ||
            c == '-' || c == '.' || c == '_' || c == '~' ||
            c == ':' || c == '/' || c == '?' || c == '#' ||
            c == '[' || c == ']' || c == '@' ||
            c == '!' || c == '$' || c == '&' || c == '\'' ||
            c == '(' || c == ')' || c == '*' || c == '+' ||
            c == ',' || c == ';' || c == '=' || c == '%');
}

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

std::string getLowerStr(const std::string& s)
{
    std::string result = s;
    for (std::string::size_type i = 0; i < result.length(); ++i) {
        result[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(result[i])));
    }
    return result;
}

void    lowerStr(std::string& s)
{
    for (std::string::size_type i = 0; i < s.length(); ++i) {
        s[i] = static_cast<char>(std::tolower(static_cast<unsigned char>(s[i])));
    }
}

std::string getUpperStr(const std::string& s)
{
    std::string result = s;
    for (std::string::size_type i = 0; i < result.length(); ++i) {
        result[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(result[i])));
    }
    return result;
}

void    upperStr(std::string& s)
{
    for (std::string::size_type i = 0; i < s.length(); ++i) {
        s[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[i])));
    }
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

void decodePercentage(std::string& url) {
    for (size_t i = 0; i < url.size(); ++i) {
        if (url[i] == '%') {
            std::string pct_encoded = url.substr(i + 1, 2);
            Logger::log(LOG_TRACE) << "pct_encoded: " << pct_encoded; 
            unsigned char pct_decoded = 0;
            extractHex(pct_encoded, pct_decoded);
            Logger::log(LOG_TRACE) << "pct decode: " << pct_decoded;
            if (pct_decoded < 0x20 || pct_decoded == '/' || pct_decoded >= 0x7f) {
                i += 2;
                continue;
            }
            url.erase(i, 3);
            url.insert(i, 1, pct_decoded);
            ++i;
        }
    }
    
}

static void collapseSlashes(std::string& url) {
    if (url.empty()) return;
    size_t i = 1;
    while (i < url.size()) {
        if (url[i - 1] == '/' && url[i] == '/') {
            url.erase(i, 1);
        } else {
            ++i;
        }
    }
}

static void removeDotSegments(std::string& url) {
    std::vector<std::string> segements;
    size_t  start = 0, prev_start = 0, end = 0;
    while (start != std::string::npos) {
        end = url.find('/', start + 1);
        Logger::log(LOG_TRACE) << "prev_start: " << prev_start << ", start: " << start << ", end: " << end;
        std::string segment = url.substr(start, end - start);
        Logger::log(LOG_TRACE) << "segment: " << segment;
        if ()

        if (segment == "/." && end < url.length() && segment[end] == '/') {
            url.erase(start, end - start);
        }
        else if (segment == "/." && end >= url.length()) {
            url.erase(start + 1);
        }
        else if (segment == "/.." && end < url.length()) {
            url.erase(prev_start, end - prev_start); // /a/b/.. | /a/b/../c
        }
        else if (segment == "/.." && end >= url.length()) {
            url.erase(prev_start, end); // /a/b/.. | /a/b/../c
        }
        else if (segment.find_first_not_of('.') == std::string::npos || (segment[0] == '/' && segment.find_first_not_of('.') == std::string::npos)) {
            url.erase(start, end - start);
        }
        prev_start = start;
        start = end;
        // break;
    }
}

std::string getNormalizedURL(const std::string& url) {
    std::string result = url;

    lowerStr(result);
    Logger::log(LOG_TRACE) << "result lower str: " << result;
    decodePercentage(result);
    Logger::log(LOG_TRACE) << "result decoding: " << result;
    collapseSlashes(result);
    Logger::log(LOG_TRACE) << "result slashes collapse: " << result;
    removeDotSegments(result);
    Logger::log(LOG_TRACE) << "result remove dot segment: " << result;
    return result;
}