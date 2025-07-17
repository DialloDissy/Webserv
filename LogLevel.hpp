#ifndef LOG_LEVEL_HPP
# define LOG_LEVEL_HPP

// Ansi Colors
# define ANSI_RESET   "\033[0m"
# define ANSI_RED     "\033[31m"
# define ANSI_GREEN   "\033[32m"
# define ANSI_YELLOW  "\033[33m"
# define ANSI_BLUE    "\033[34m"
# define ANSI_MAGENTA "\033[35m"
# define ANSI_CYAN    "\033[36m"
# define ANSI_GRAY    "\033[90m"


// X-Macros
#define LOG_LEVEL_LIST \
    LOG_LEVEL(TRACE, "trace", ANSI_CYAN) \
    LOG_LEVEL(DEBUG, "debug", ANSI_GREEN) \
    LOG_LEVEL(INFO, "info", ANSI_BLUE) \
    LOG_LEVEL(WARN, "warn", ANSI_YELLOW) \
    LOG_LEVEL(ERROR, "error", ANSI_RED) \
    LOG_LEVEL(FATAL, "fatal", ANSI_MAGENTA) \


// LogLevel enum
#define LOG_LEVEL(name, str, color) LOG_##name,
enum LogLevel {
    LOG_LEVEL_LIST
    LOG_LEVEL_COUNT,
    LOG_UNKNOWN = LOG_LEVEL_COUNT,
    LOG_LOWEST = 0
};
#undef LOG_LEVEL

#endif