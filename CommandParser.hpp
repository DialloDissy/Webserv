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
        const std::string&  getLogFile() const { return config_path_; } 
        const std::string&  getLogLevelStr() const { return log_level_str_; }
        bool                isQuiet() const { return quiet_; } 

    private:
        CommandParser(const CommandParser& copy);
        CommandParser&  operator=(const CommandParser& rhs);

        std::string config_path_;
        std::string log_file_;
        std::string log_level_str_;
        bool        quiet_;

        static const std::string kLogLevelStrs_[];
        bool    isValidLogLevelStr_(const std::string& str) const;
};


#endif