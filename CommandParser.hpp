#ifndef COMMAND_PARSER_HPP
# define COMMAND_PARSER_HPP

#include "LogLevel.hpp"
#include <string>

class CommandParser
{
    public:
        CommandParser();
        ~CommandParser();

        bool    parse(int ac, char** av);

        const std::string&  getConfigPath() const { return config_path_; } 
        const std::string&  getLogFile() const { return log_file_; } 
        LogLevel            getLogLevel() const { return log_level_; }
        bool                isQuiet() const { return quiet_; } 

    private:
        CommandParser(const CommandParser& copy);
        CommandParser&  operator=(const CommandParser& rhs);

        std::string config_path_;
        std::string log_file_;
        LogLevel    log_level_;
        bool        quiet_;

        std::string http_request_; // TODO - remove this when no more need

        LogLevel    strToLogLevel_(const std::string& str) const;
};


#endif