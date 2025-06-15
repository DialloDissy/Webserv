#ifndef LOGGER_HPP
# define LOGGER_HPP

# include "LogLevel.hpp"
# include "LogStream.hpp"
# include <string>
# include <fstream>

class Logger
{
    public:
        static void         init(LogLevel min_level, const std::string& log_file_path, bool quiet);
        static LogStream    log(LogLevel level);
        static void         shutdown(); // Closes log file (and flushes)

    private:
        Logger();
        Logger(const Logger& copy);
        Logger& operator=(const Logger& rhs);
        ~Logger();

        static bool             is_init_;
        static bool             quiet_;
        static std::ofstream    ofs_log_;
        static LogLevel         min_level_;

};

#endif