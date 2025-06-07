#include "CommandParser.hpp"
#include <iostream>
#include <algorithm>
#include "utils.hpp"

#define LOG_LEVEL(name, str) str,
const std::string CommandParser::kLogLevelStrs_[] = {
        LOG_LEVEL_LIST
};
#undef LOG_LEVEL

CommandParser::CommandParser():
    log_level_str_(kLogLevelStrs_[LOG_INFO]),
    quiet_(false)
{
}

CommandParser::~CommandParser()
{}

bool    CommandParser::isValidLogLevelStr_(const std::string& str) const
{
    static const std::string *begin = kLogLevelStrs_;
    static const std::string *end = begin + LOG_LEVEL_COUNT;
    return (find(begin, end, str) != end);
    // for (int i = 0; i < LOG_LEVEL_COUNT; ++i) {
    //     if (kLogLevelStrs_[i] == str) {
    //         return true;
    //     }
    // }
    // return false;
}

bool    CommandParser::parse(int ac, char** av)
{
    if (ac < 2) {
        std::cerr << "Usage: webserv <config> [--log-level LEVEL] [--file FILE] [--quiet]" << std::endl;
        return false;
    }
    config_path_ = av[1];
    for (int i = 2; i < ac; ++i) {
        std::string arg = av[i];
        if (arg == "--log-level") {
            if (i + 1 == ac) {
                break;
            }
            log_level_str_ = lowerStr(av[++i]);
            if (!isValidLogLevelStr_(log_level_str_)) {
                std::cerr << "webserv: unknown log level: " << log_level_str_ << std::endl;
                return false;
            }
        } else if (arg == "--file") {
            if (i + 1 == ac) {
                break;
            }
            log_file_ = av[++i];
        } else if (arg == "--quiet") {
            quiet_ = true;
        } else {
            std::cerr << "webserv: unknown or incomplete option: " << arg << std::endl;
            return false; 
        }
    }
    return true;
}