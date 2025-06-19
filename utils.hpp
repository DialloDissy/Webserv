#ifndef UTILS_HPP
# define UTILS_HPP

#include <string>
#include <sstream>

bool isValidURI(const std::string& uri);
std::string trim(const std::string& s, const char* charset);
std::string trim(const std::string& s, const std::string& charset);
std::string lowerStr(const std::string& s);
std::string upperStr(const std::string& s);
bool    wholeWordMatch(const std::string& list, const std::string& word);
bool    checkIntPort(const long value);
std::string concatenateURL(const std::string& url1, const std::string& url2);

template<typename T>
bool extractHex(const std::string& hexString, T& result) {
    std::stringstream ss;
    ss << std::hex << hexString; // Put the string into the stringstream and set hex mode

    ss >> result;

    if (ss.fail() || !ss.eof()) {
        return false; // Conversion failed or extra characters present
    }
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