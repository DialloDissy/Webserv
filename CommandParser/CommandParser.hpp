#ifndef COMMAND_PARSER_HPP
# define COMMAND_PARSER_HPP

#include "LogLevel.hpp"
#include <string>

class CommandParser
{
    public:
        CommandParser(int argc, int argv);
        ~CommandParser();

        bool    parse(int argc, char** argv);

        const std::string&  getConfigPath() const { return config_path_; } 
        const std::string&  getLogFile() const { return config_path_; } 
        LogLevel            getLogLevel() const { return log_level_; }
        bool                isQuiet() const { return quiet_; } 

    private:
        CommandParser();
        CommandParser(const CommandParser& copy);
        CommandParser&  operator=(const CommandParser& rhs);

        int         argc_;
        int         argv_;

        std::string config_path_;
        std::string log_file_;
        LogLevel    log_level_;
        bool        quiet_;
};


#endif