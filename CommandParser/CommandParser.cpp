#include "CommandParser.hpp"

CommandParser::CommandParser(int argc, int argv):
    argc_(argc),
    argv_(argv),
    log_level_(LOG_INFO),
    quiet_(false)
{
}

