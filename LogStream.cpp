#include "LogStream.hpp"
#include <iostream>
#include "utils.hpp"

LogStream::LogStream(
    const LogLevel min_level,
    const LogLevel level,
    const bool quiet,
    std::ofstream*   log_file
):
    is_log_to_display_(min_level <= level),
    quiet_(quiet),
    log_file_(log_file)
{
    if (is_log_to_display_) {
        oss_ << "[" << getTimestamp_() << "][" << levelToString_(level) << "] "; 
    }
}

LogStream::~LogStream()
{
    if (is_log_to_display_) {
        if (!quiet_) {
            std::cout << oss_.str() << std::endl;
        }
        if (log_file_->is_open()) {
            *log_file_ << oss_.str() << std::endl;
        }
    }
}


LogStream::LogStream(const LogStream& copy):
    is_log_to_display_(copy.is_log_to_display_),
    quiet_(copy.quiet_),
    log_file_(copy.log_file_)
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
