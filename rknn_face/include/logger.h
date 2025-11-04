#ifndef LOGGER_H
#define LOGGER_H
#ifdef __cplusplus
extern "C" {
#endif
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define COLOR_RED "\x1b[31m"
#define COLOR_GREEN "\x1b[32m"
#define COLOR_YELLOW "\x1b[33m"
#define COLOR_BLUE "\x1b[34m"
#define COLOR_MAGENTA "\x1b[35m"
#define COLOR_CYAN "\x1b[36m"
#define COLOR_RESET "\x1b[0m"

typedef enum {
    LOG_DEBUG,
    LOG_INFO,
    LOG_WARNING,
    LOG_ERROR,
    LOG_CRITICAL
} LogLevel;

typedef struct {
    LogLevel min_level;
    FILE* log_file;
    char* log_filename;
    long max_file_size;
    int max_files;
    int enabled_tags[256];
    int tag_count;
} Logger;

/**
 * @brief Get the singleton instance of the logger
 *
 * @return Logger* Pointer to the global logger instance
 */
Logger* get_logger(void);

/**
 * @brief Initialize a new logger with specified parameters
 *
 * @param filename Name of the log file
 * @param min_level Minimum log level to record
 * @param max_file_size Maximum size of log file in bytes
 * @param max_files Maximum number of archived log files
 * @return Logger* Pointer to the initialized logger
 */
Logger* logger_init(const char* filename, LogLevel min_level, long max_file_size, int max_files);

/**
 * @brief Destroy the logger and free associated resources
 *
 * @param logger Pointer to the logger instance
 */
void logger_destroy(Logger* logger);

/**
 * @brief Enable logging for a specific tag
 *
 * @param logger Pointer to the logger instance
 * @param tag Tag to enable (in hexadecimal string format, e.g., "0x01")
 */
void logger_enable_tag(Logger* logger, const char* tag);

/**
 * @brief Disable logging for a specific tag
 *
 * @param logger Pointer to the logger instance
 * @param tag Tag to disable (in hexadecimal string format, e.g., "0x01")
 */
void logger_disable_tag(Logger* logger, const char* tag);

/**
 * @brief Log a message with specified level and tag
 *
 * @param logger Pointer to the logger instance
 * @param level Log level (DEBUG, INFO, WARNING, ERROR, CRITICAL)
 * @param tag Tag associated with the log message
 * @param format Format string for the log message
 */
void log_message(Logger* logger, LogLevel level, const char* tag, const char* format, ...);

#define LOG_DEBUG(tag, format, ...) log_message(get_logger(), LOG_DEBUG, tag, format, ##__VA_ARGS__)
#define LOG_INFO(tag, format, ...) log_message(get_logger(), LOG_INFO, tag, format, ##__VA_ARGS__)
#define LOG_WARNING(tag, format, ...) log_message(get_logger(), LOG_WARNING, tag, format, ##__VA_ARGS__)
#define LOG_ERROR(tag, format, ...) log_message(get_logger(), LOG_ERROR, tag, format, ##__VA_ARGS__)
#define LOG_CRITICAL(tag, format, ...) log_message(get_logger(), LOG_CRITICAL, tag, format, ##__VA_ARGS__)

#ifdef __cplusplus
}
#endif
#endif
