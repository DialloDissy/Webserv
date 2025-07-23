#include "LogStream.hpp"
#include <iostream>
#include "utils.hpp"
#include <ctime>

LogStream::LogStream(
    const LogLevel min_level,
    const LogLevel level,
    const bool quiet,
    std::ofstream* log_file,
    std::ostream* out_stream
):
    is_log_to_display_(level < LOG_UNKNOWN && level >= min_level),
    level_(level),
    out_stream_(out_stream),
    quiet_(quiet),
    log_file_(log_file)
{
}

LogStream::~LogStream()
{
    if (!is_log_to_display_) {
        return ;
    }

    std::string timestamp = getTimestamp_();
    std::string level_str = getUpperStr(levelToString_(level_));

    if (!quiet_) {
        *out_stream_ << ANSI_GRAY << "[" << timestamp << "]"
                  << ANSI_RESET
                  << getLogColor_(level_) << "[" << level_str << "]"
                  << ANSI_RESET << " " << oss_.str() << std::endl;
    }
    if (log_file_ && log_file_->is_open()) {
        *log_file_ << "[" << timestamp << "]"
                   << "[" << level_str << "]"
                   << " " << oss_.str() << std::endl;
    }
}


LogStream::LogStream(const LogStream& copy):
    is_log_to_display_(copy.is_log_to_display_),
    level_(copy.level_),
    quiet_(copy.quiet_),
    log_file_(copy.log_file_)
{
    oss_.str(copy.oss_.str());
    oss_.clear(copy.oss_.rdstate());
}

std::string LogStream::getTimestamp_() const {
    time_t now = std::time(0);
    struct tm t;
    ::localtime_r(&now, &t);

    char buf[32];
    ::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &t);
    return std::string(buf);
}

std::string LogStream::levelToString_(LogLevel level) const
{
    #define LOG_LEVEL(name, str, color) str,
    static const char*  kLogLevelStrs[] = { LOG_LEVEL_LIST };
    #undef LOG_LEVEL

    return kLogLevelStrs[level];
}

const char* LogStream::getLogColor_(LogLevel level) const
{
    #define LOG_LEVEL(name, str, color) color,
    static const char* kLogLevelColors[] = { LOG_LEVEL_LIST };
    #undef LOG_LEVEL

    return kLogLevelColors[level];
}
