#ifndef LOG_LEVEL_HPP
# define LOG_LEVEL_HPP

#define LOG_LEVEL_LIST \
    LOG_LEVEL(TRACE, "trace") \
    LOG_LEVEL(DEBUG, "debug") \
    LOG_LEVEL(INFO, "info") \
    LOG_LEVEL(WARN, "warn") \
    LOG_LEVEL(ERROR, "error") \
    LOG_LEVEL(FATAL, "fatal")



#define LOG_LEVEL(name, str) LOG_##name,
enum LogLevel {
    LOG_LEVEL_LIST
};
#undef LOG_LEVEL

#endif