#include "utils.hpp"
#include <limits.h>
#include "Logger.hpp"
#include <vector>
#include <sstream>
#include <ctime>
#include <fcntl.h>
#include <cstdio>

static bool isValidUriChar(unsigned char c) {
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

std::string gettrim(const std::string& s, const char* charset) {
    std::string::size_type start = s.find_first_not_of(charset);
    std::string::size_type end = s.find_last_not_of(charset);
    return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
}

std::string gettrim(const std::string& s, const std::string& charset) {
    std::string::size_type start = s.find_first_not_of(charset);
    std::string::size_type end = s.find_last_not_of(charset);
    return (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
}

// In-place trim functions
void trim(std::string& s, const char* charset) {
    std::string::size_type start = s.find_first_not_of(charset);
    std::string::size_type end = s.find_last_not_of(charset);
    if (start == std::string::npos) {
        s.clear();
    } else {
        s = s.substr(start, end - start + 1);
    }
}

void trim(std::string& s, const std::string& charset) {
    std::string::size_type start = s.find_first_not_of(charset);
    std::string::size_type end = s.find_last_not_of(charset);
    if (start == std::string::npos) {
        s.clear();
    } else {
        s = s.substr(start, end - start + 1);
    }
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
        if (caseInsensitiveEquality(token, word)) {
            return true;
        }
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
    if (url1[url1.size() - 1] != '/' && url2[0] != '/') {
        return url1 + "/" + url2;
    }
    return url1 + url2;
}

static bool decodePercentage(std::string& url) {
    for (size_t i = 0; i < url.size(); ++i) {
        if (url[i] == '%') {
            std::string pct_encoded = url.substr(i + 1, 2);
            Logger::log(LOG_TRACE) << "pct_encoded: " << pct_encoded; 
            unsigned char pct_decoded = 0;
            if (!extractHex(pct_encoded, pct_decoded)) {
                return false;
            }
            Logger::log(LOG_TRACE) << "pct decode: " << pct_decoded;
            url.erase(i, 3);
            url.insert(i, 1, pct_decoded);
        }
    }
    return true;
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

inline static bool isRoot(const std::string& url) {
    return url.empty() || url == "/";
}

static bool removeDotSegments(std::string& path) {
    std::string input = path;
    std::string output = "";

    while (!input.empty()) {
        // A. Reject and Remove respectively leading "../" or "./"
        if (input.size() >= 3 && input.compare(0, 3, "../") == 0) {
            return false; // we reject the traversal attack
        } else if (input.size() >= 2 && input.compare(0, 2, "./") == 0) {
            input.erase(0, 2);
        }
        // B. Replace "/./" or "/." with "/"
        else if (input.size() >= 3 && input.compare(0, 3, "/./") == 0) {
            input.replace(0, 3, "/");
        } else if (input == "/.") {
            input = "/";
        }
        // C. Handle "/../" or "/.." by removing last output segment
        else if (input.size() >= 4 && input.compare(0, 4, "/../") == 0) {
            if (isRoot(output)) {
                return false; // we reject the traversal attack
            }
            input.replace(0, 4, "/");
            // Remove last segment from output
            std::size_t last_slash = output.rfind('/');
            if (last_slash != std::string::npos) {
                output.erase(last_slash);
            } else {
                output.clear();
            }
        } else if (input == "/..") {
            if (isRoot(output)) {
                return false; // we reject the traversal attack
            }
            input = "/";
            // Remove last segment from output
            std::size_t last_slash = output.rfind('/');
            if (last_slash != std::string::npos) {
                output.erase(last_slash);
            } else {
                output.clear();
            }
        }
        // D. Remove & Reject respectively standalone "." or ".."
        else if (input == ".") {
            input.clear();
        }
        else if (input == "..") {
            return false; // we reject the traversal attack
        }
        // E. Move first path segment to output
        else {
            std::size_t pos = input.find('/');
            if (pos == 0) {
                // Handle absolute path segment starting with '/'
                pos = input.find('/', 1);
            }
            if (pos == std::string::npos) {
                // No more slashes, entire input is one segment
                output += input;
                input.clear();
            } else {
                // Extract segment (including leading '/') and move to output
                output.append(input, 0, pos);
                input.erase(0, pos);
            }
        }
    }

    path = output;
    return true;
}

// static void removeDotSegments(std::string& url) {

//     std::vector<std::string> segments;
//     {
//         std::istringstream  iss(url);
//         std::string         seg;
//         while (!iss.eof()) {
//             getline(iss, seg, '/');
//             if (seg.empty() && !iss.eof()) {
//                 segments.push_back("/");
//             }
//             else if (seg == ".." && !segments.empty()) {
//                 segments.pop_back();
//             }
//             else if (seg != "." && seg != "..") {
//                 segments.push_back((iss.eof() ? seg : seg + "/"));
//             }
//         }
//     }
//     std::string result;
//     for (size_t i = 0; i < segments.size(); ++i) {
//         result += segments[i];
//     }
//     if (result.empty()) {
//         result = "/";
//     }
//     url.swap(result);



    // std::vector<std::string> segments;
    // size_t  start = 0;
    // while (start < url.size()) {
    //     size_t next = url.find('/', start + 1);
    //     Logger::log(LOG_TRACE) << "start: " << start << ", next: " << next;
    //     std::string segment = url.substr(start, next - start);
    //     Logger::log(LOG_TRACE) << "segment: " << segment;
    //     if (segment == "/..") {
    //         if (!segments.empty()) {
    //             segments.pop_back();
    //         }
    //         if (next == std::string::npos) {
    //             segments.push_back("/");
    //         }
    //     }
    //     else if (segment == "/.") {
    //         if (next == std::string::npos) {
    //             segments.push_back("/");
    //         }
    //     }
    //     else if (segment != "." && segment != "..") {
    //         segments.push_back(segment);
    //     }
    //     start = next;
    // }
    // std::string result;
    // for (size_t i = 0; i < segments.size(); ++i) {
    //     result += segments[i];
    // }
    // if (result.empty()) {
    //     result = "/";
    // }
    // url.swap(result);
// }

// Checks if the character is a printable ASCII character (except DEL), which is considered "safe" for use in decoded URL paths.
bool isPrintableChar(unsigned char c) {
    return (c >= 0x20 && c < 0x7f);
}

static bool isDecodedPathSafe(const std::string& path) {
    for (size_t i = 0; i < path.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(path[i]);
        if (!isPrintableChar(c)) {
            return false;
        }
    }
    return true;
}

bool    normalizeURL(std::string& url) {
    std::string normalized_url = url;

    Logger::log(LOG_TRACE) << "initial state: " << url;
    if (!decodePercentage(normalized_url)) {
        return false;
    }
    Logger::log(LOG_TRACE) << "result decoding: " << normalized_url;
    if (!isDecodedPathSafe(normalized_url)) {
        return false;
    }
    collapseSlashes(normalized_url);
    Logger::log(LOG_TRACE) << "result slashes collapse: " << normalized_url;
    if (!removeDotSegments(normalized_url)) {
        return false;
    }
    Logger::log(LOG_TRACE) << "result remove dot segment: " << normalized_url;
    url = normalized_url;
    return true;
}

static bool isTChar(unsigned char c) {
    return (std::isalnum(static_cast<unsigned char>(c)) ||  // ALPHA / DIGIT
            c == '!' || c == '#' || c == '$' || c == '%' ||
            c == '&' || c == '\'' || c == '*' || c == '+' ||
            c == '-' || c == '.' || c == '^' || c == '_' ||
            c == '`' || c == '|' || c == '~');
}

bool isTCharString(const std::string& s) {
    for (std::string::const_iterator it = s.begin(); it != s.end(); ++it) {
        if (!isTChar(*it))
            return false;
    }
    return true;
}

static inline bool isVChar(unsigned char c) {
    return (c >= 0x21 && c <= 0x7E);
}

static inline bool isObsTextChar(unsigned char c) {

    return (c >= 0x80);
}

static bool isValidQdTextChar(unsigned char c) {
    return (c == 0x09 ||
            c == ' ' ||
            c == 0x21 ||
            (c >= 0x23 && c <= 0x5b) ||
            (c >= 0x5d && c <= 0x7e) ||
            isObsTextChar(c));
}

static bool isValidQuotedPairChar(unsigned char c) {
    return (c == 0x09 ||
            c == ' ' ||
            isVChar(c) ||
            isObsTextChar(c));
}

bool    evaluateQuotedString(std::string& str) {
    if (str[0] != '\"') {
        return false;
    }
    str.erase(0, 1);
    for (size_t i = 0; i < str.size(); ++i) {
        if (str[i] == '\"') {
            if (i + 1 != str.size()) {
                return false;
            }
            str.erase(i, 1);
            break ;
        }
        else if (str[i] == '\\') {
            if (!isValidQuotedPairChar(str[i + 1])) {
                return false;
            }
            str.erase(i++, 1);
        }
        else if (!isValidQdTextChar(str[i])) {
            return false;
        }
    }
    return true;
}

std::string generateTimestampFilename() {
    std::ostringstream oss;
    std::time_t t = std::time(0);
    std::tm* now = std::localtime(&t);
    oss << (now->tm_year + 1900)
        << (now->tm_mon + 1)
        << now->tm_mday
        << "_"
        << now->tm_hour
        << now->tm_min
        << now->tm_sec;
    return oss.str();
}

bool isForbiddenHeaderFieldChar(const std::string &line)
{
    for (size_t i = 0; i < line.size(); ++i) {
        unsigned char c = line[i];
        if (c < 0x20 && c != 0x09) { // Allow only HT (\t)
            return true; // Invalid character in line
        }
    }
    return(false);
}

bool containsNonASCIIChar(const std::string& s) {
    for (size_t i = 0; i < s.size(); ++i) {
        if (static_cast<unsigned char>(s[i]) > 127) {
            return true;
        }
    }
    return false;
}

ResourceType getResourceType_(const std::string &path)
{
    struct stat path_stat;
    stat(path.c_str(), &path_stat);
    if (S_ISREG(path_stat.st_mode))
        return REGULAR_FILE_TYPE_;
    else if (S_ISDIR(path_stat.st_mode))
        return DIR_TYPE_;
    return OTHER_TYPE_;
}

void    setNonBlocking(int fd)
{
    fcntl(fd, F_SETFL , O_NONBLOCK | FD_CLOEXEC);
}

bool caseInsensitiveEquality(std::string s1, std::string s2)
{
    lowerStr(s1);
    lowerStr(s2);
    return (s1 == s2);
}

long stringToInt(const std::string& str) 
{
    int i  = 0;
    
    while(isspace(str[i]))
        i++;
    if(!isdigit(str[i]))
        return(-1);
    std::istringstream iss(str);
    long result;
    iss >> result;
    // Vérifie si la conversion a échoué
    if (iss.fail() || !iss.eof()) 
    {
        return (-1);  
    }
    return (result);
}

std::string intToString(int value) {
    std::ostringstream oss;
    oss << value;
    if (oss.fail()) 
    {
        return "";  
    }
    return oss.str();
}


// WARN - percentage encoded not accepted because no UTF8 handling
bool isValidHTTPHost(const std::string& s) {
    static const std::string unreserved_non_alnum  = "-._~";
    static const std::string hex_digit = "0123456789ABCDEFabcdef";
    static const std::string sub_delims = "!$&'()*+,;=";

    if (s.empty()) {
        return false;
    }

    Logger::log(LOG_TRACE) << "[function call] isValidHTTPHost()";
    Logger::log(LOG_TRACE) << "s: " << s;
    for (size_t i = 0; i < s.size(); ++i) {
        char c = s[i];
        if (
            !std::isalnum(c) && unreserved_non_alnum.find(c) == std::string::npos &&
            sub_delims.find(c) == std::string::npos
        ) {
            Logger::log(LOG_TRACE) << "returned false on index " << i;
            Logger::log(LOG_TRACE) << "[end function] isValidHTTPHost()";
            return false;
        }
    }
    Logger::log(LOG_TRACE) << "[end function] isValidHTTPHost()";
    return true;
}

static bool epollOperation(int epoll_fd, int socket_fd, uint32_t event_mask, int operation) {
    struct epoll_event ev;
    ev.events = event_mask;
    ev.data.fd = socket_fd;
    
    if (epoll_ctl(epoll_fd, operation, socket_fd, &ev) == -1) {
        const char* op_name = (operation == EPOLL_CTL_ADD) ? "ADD" : "MOD";
        perror(("epoll_ctl " + std::string(op_name)).c_str());
        return false;
    }
    return true;
}

bool epollAddEvent(int epoll_fd, int socket_fd, uint32_t event_mask) {
    return epollOperation(epoll_fd, socket_fd, event_mask, EPOLL_CTL_ADD);
}

bool epollModifyEvent(int epoll_fd, int socket_fd, uint32_t event_mask) {
    return epollOperation(epoll_fd, socket_fd, event_mask, EPOLL_CTL_MOD);
}

bool    isErrorStatus(HttpStatusCode code) {
    return (code >= 400 && code <= 599);
}
