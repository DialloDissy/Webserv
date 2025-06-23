#include "CommandParser.hpp"
#include <iostream>
#include "utils.hpp"

CommandParser::CommandParser():
    log_level_(LOG_INFO),
    quiet_(false)
{
}

CommandParser::~CommandParser()
{}

LogLevel CommandParser::strToLogLevel_(const std::string& str) const
{
    #define LOG_LEVEL(name, str, color) str,
    static const std::string kLogLevelStrs[] = {
            LOG_LEVEL_LIST
    };
    #undef LOG_LEVEL

    for (int i = 0; i < LOG_LEVEL_COUNT; ++i) {
        if (kLogLevelStrs[i] == str) {
            return static_cast<LogLevel>(i);
        }
    }
    return LOG_UNKNOWN;
}

bool    CommandParser::parse(int ac, char** av)
{
    // if (ac < 2) {
    if (ac < 3 ) {
        // TODO - remove http_request as file argument
        // std::cerr << "Usage: webserv <config> [--log-level LEVEL] [--file FILE] [--quiet]" << std::endl;
        std::cerr << "Usage: webserv <config> <http_request> [--log-level LEVEL] [--file FILE] [--quiet]" << std::endl;
        return false;
    }
    config_path_ = av[1];
    http_request_ = av[2]; // TODO -remove this when no more need
    // for (int i = 2; i < ac; ++i) {
    for (int i = 3; i < ac; ++i) {
        std::string arg = av[i];
        if (arg == "--log-level") {
            if (i + 1 == ac) {
                break;
            }
            arg = getLowerStr(av[++i]);
            log_level_ = strToLogLevel_(arg);
            if (log_level_ == LOG_UNKNOWN) {
                std::cerr << "webserv: unknown log level: " << arg << std::endl;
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