#include "Logger.hpp"
#include <iostream>
#include "utils.hpp"

bool        Logger::is_init_ = false;
bool        Logger::quiet_ = false;
LogLevel    Logger::min_log_level_ = LOG_INFO;
std::string Logger::log_file_;

LogStream::LogStream(const LogLevel min_level, const LogLevel level):
    is_log_to_display_(min_level <= level)
{
    if (is_log_to_display_) {
        oss_ << "[" << getTimestamp_() << "][" << levelToString_(level) << "] "; 
    }
}

LogStream::~LogStream()
{
    if (is_log_to_display_) {
        std::cout << oss_.str() << std::endl;
    }
}


LogStream::LogStream(const LogStream& copy)
    : is_log_to_display_(copy.is_log_to_display_)
{
    oss_.str(copy.oss_.str());
    oss_.clear(copy.oss_.rdstate());
}

std::string LogStream::getTimestamp_() const {
    time_t now = time(NULL);
    struct tm t;
    localtime_r(&now, &t);

    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &t);
    return std::string(buf);
}

std::string LogStream::levelToString_(LogLevel level) const
{
    #define LOG_LEVEL(name, str) str,
    static const char*  kLogLevelStrs[] = {
        LOG_LEVEL_LIST
    };
    #undef LOG_LEVEL
    return upperStr(kLogLevelStrs[level]);
}

void    Logger::init(LogLevel log_level, const std::string& log_file, bool quiet)
{
    if (is_init_) {
        return ;
    }
    min_log_level_ = log_level;
    log_file_ = log_file;
    quiet_ = quiet;
    is_init_ = true;
}


LogStream    Logger::log(LogLevel log_level)
{
    return LogStream(min_log_level_, log_level);       
}
