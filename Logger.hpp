#ifndef LOGGER_HPP
# define LOGGER_HPP

# include "LogLevel.hpp"
# include <string>
# include <sstream>

class LogStream
{
    public:
        LogStream(const LogLevel min_level, const LogLevel level);
        LogStream(const LogStream& copy);
        ~LogStream();

        template<typename T>
        LogStream& operator<<(const T& val) {
            if (is_log_to_display_) {
                oss_ << val;
            }
            return *this;
        }

    private:
        LogStream();
        LogStream& operator=(const LogStream& rhs);

        std::ostringstream oss_;
        const bool      is_log_to_display_;

        std::string getTimestamp_() const;
        std::string levelToString_(LogLevel level) const;

};

class Logger
{
    public:
        static void         init(LogLevel log_level, const std::string& log_file, bool quiet);
        static LogStream    log(LogLevel log_level);

    private:
        Logger();
        Logger(const Logger& copy);
        Logger& operator=(const Logger& rhs);
        ~Logger();

        static bool         is_init_;
        static bool         quiet_;
        static std::string  log_file_;
        static LogLevel     min_log_level_;

};

#endif