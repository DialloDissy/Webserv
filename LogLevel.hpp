#ifndef LOG_LEVEL_HPP
# define LOG_LEVEL_HPP

// X-Macros
#define LOG_LEVEL_LIST \
    LOG_LEVEL(TRACE, "trace") \
    LOG_LEVEL(DEBUG, "debug") \
    LOG_LEVEL(INFO, "info") \
    LOG_LEVEL(WARN, "warn") \
    LOG_LEVEL(ERROR, "error") \
    LOG_LEVEL(FATAL, "fatal")


// LogLevel enum
#define LOG_LEVEL(name, str) LOG_##name,
enum LogLevel {
    LOG_LEVEL_LIST
    LOG_LEVEL_COUNT,
    LOG_UNKNOWN = LOG_LEVEL_COUNT
};
#undef LOG_LEVEL

#endif