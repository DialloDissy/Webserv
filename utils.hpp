#ifndef UTILS_HPP
# define UTILS_HPP

#include <string>
#include <sstream>
#include <limits>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/epoll.h>
#include "defs.hpp"


bool isValidURI(const std::string& uri);
bool isTCharString(const std::string& s);
std::string gettrim(const std::string& s, const char* charset);
std::string gettrim(const std::string& s, const std::string& charset);
void    trim(std::string& s, const char* charset);
void    trim(std::string& s, const std::string& charset);
void        lowerStr(std::string& s);
void        upperStr(std::string& s);
std::string getLowerStr(const std::string& s);
std::string getUpperStr(const std::string& s);
bool    wholeWordMatch(const std::string& list, const std::string& word);
bool    checkIntPort(const long value);
std::string concatenateURL(const std::string& url1, const std::string& url2);
bool    normalizeURL(std::string& url);
bool    evaluateQuotedString(std::string& str);
std::string generateTimestampFilename();
bool isForbiddenHeaderFieldChar(const std::string &line);
bool containsNonASCIIChar(const std::string& s);
bool isPrintableChar(unsigned char c);
void    setNonBlocking(int fd);
bool caseInsensitiveEquality(std::string s1, std::string s2);
long stringToInt(const std::string& str);
std::string intToString(int value);
bool caseInsensitiveEquality(std::string s1, std::string s2);


bool isValidHTTPHost(const std::string& s);
bool isErrorStatus(HttpStatusCode code);


bool epollAddEvent(int epoll_fd, int socket_fd, uint32_t event_mask);
bool epollModifyEvent(int epoll_fd, int socket_fd, uint32_t event_mask);

typedef enum {
        OTHER_TYPE_,
        REGULAR_FILE_TYPE_,
        DIR_TYPE_,
        NB_RESSOURCE_TYPE_
    }   ResourceType;
ResourceType    getResourceType_(const std::string& path);


template<typename T>
bool extractHex(const std::string& hexString, T& result) {
    std::stringstream ss;
    ss << std::hex << hexString; // Put the string into the stringstream and set hex mode

    unsigned long long  temp;
    ss >> temp;

    if (ss.fail() || !ss.eof()) {
        return false; // Conversion failed or extra characters present
    }
    // Check if the value fits in type T
    if (temp > std::numeric_limits<T>::max()) {
        return false;
    }
    result = static_cast<T>(temp);
    return true; // Conversion successful
}

// Generic function to convert any numeric type to string
template <typename T>
std::string nbrToStr(T value) {
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

#endif