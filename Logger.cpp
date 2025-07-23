#include "Logger.hpp"
#include <iostream>
#include "utils.hpp"

bool            Logger::is_init_ = false;
bool            Logger::quiet_ = false;
LogLevel        Logger::min_level_ = LOG_INFO;
std::ofstream   Logger::ofs_log_;

void    Logger::init(LogLevel min_level, const std::string& log_file_path, bool quiet)
{
    if (is_init_) {
        return ;
    }
    if (min_level < LOG_LOWEST || min_level >= LOG_UNKNOWN) {
        return ;
    }
    min_level_ = min_level;
    quiet_ = quiet;
    if (!log_file_path.empty()) {
        ofs_log_.open(log_file_path.c_str(), std::ios::out | std::ios::app);
    }
    is_init_ = true;
}


LogStream    Logger::log(LogLevel log_level, std::ostream& out_stream)
{
    if (!is_init_) {
        return LogStream(min_level_, LOG_UNKNOWN, quiet_, 0, &out_stream);
    }
    return LogStream(min_level_, log_level, quiet_, &ofs_log_, &out_stream);       
}

bool Logger::isEnabledLevel(LogLevel level) {
    return is_init_ && level >= min_level_ && level < LOG_UNKNOWN;
}


void    Logger::shutdown() {
    if (is_init_ && ofs_log_.is_open()) {
        ofs_log_.flush();
        ofs_log_.close();
    }
    is_init_ = false; // Optional safety
}
