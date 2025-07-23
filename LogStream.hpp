#ifndef LOG_STREAM_HPP
# define LOG_STREAM_HPP

# include "LogLevel.hpp"
# include <sstream>
# include <fstream>

class LogStream
{
    public:
        LogStream(const LogLevel min_level, const LogLevel level, const bool quiet, std::ofstream* log_file, std::ostream* out_stream);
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

        const bool          is_log_to_display_;
        std::ostringstream  oss_;
        const LogLevel      level_;
        // Terminal logging
        std::ostream* out_stream_;
        const bool          quiet_;
        // File logging
        std::ofstream*      log_file_;

        std::string getTimestamp_() const;
        std::string levelToString_(LogLevel level) const;
        const char* getLogColor_(LogLevel level) const;

};

#endif