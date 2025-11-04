#include "logger.h"

#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>

#define MKDIR(path) mkdir(path, 0755)
static Logger* global_logger = NULL;

Logger* get_logger(void) {
    if (!global_logger) {
        global_logger = logger_init("/userdata/logs/app.log", LOG_DEBUG, 1024 * 1024, 5);
    }
    return global_logger;
}

static const char* get_level_name(LogLevel level) {
    switch (level) {
    case LOG_DEBUG:
        return "DEBUG";
    case LOG_INFO:
        return "INFO";
    case LOG_WARNING:
        return "WARNING";
    case LOG_ERROR:
        return "ERROR";
    case LOG_CRITICAL:
        return "CRITICAL";
    default:
        return "UNKNOWN";
    }
}

static const char* get_level_color(LogLevel level) {
    switch (level) {
    case LOG_DEBUG:
        return COLOR_CYAN;
    case LOG_INFO:
        return COLOR_GREEN;
    case LOG_WARNING:
        return COLOR_YELLOW;
    case LOG_ERROR:
        return COLOR_RED;
    case LOG_CRITICAL:
        return COLOR_MAGENTA;
    default:
        return COLOR_RESET;
    }
}

static void create_log_directory(const char* filename) {
    char dir[256];
    strncpy(dir, filename, sizeof(dir));
    char* last_slash = strrchr(dir, '/');
    if (last_slash) {
        *last_slash = '\0';
        char* p = dir;
        while (*p) {
            if (*p == '/') {
                *p = '\0';
                if (strlen(dir) > 0 && access(dir, F_OK) != 0) {
                    MKDIR(dir);
                }
                *p = '/';
            }
            p++;
        }
        if (strlen(dir) > 0 && access(dir, F_OK) != 0) {
            MKDIR(dir);
        }
    }
}

static void rotate_log_file(Logger* logger) {
    if (!logger->log_file || !logger->log_filename)
        return;

    fseek(logger->log_file, 0, SEEK_END);
    long file_size = ftell(logger->log_file);
    if (file_size < logger->max_file_size)
        return;

    fclose(logger->log_file);

    char old_filename[256];
    snprintf(old_filename, sizeof(old_filename), "%s.%d", logger->log_filename, logger->max_files);
    remove(old_filename);

    for (int i = logger->max_files - 1; i >= 1; i--) {
        char old_name[256], new_name[256];
        snprintf(old_name, sizeof(old_name), "%s.%d", logger->log_filename, i);
        snprintf(new_name, sizeof(new_name), "%s.%d", logger->log_filename, i + 1);
        rename(old_name, new_name);
    }

    char new_filename[256];
    snprintf(new_filename, sizeof(new_filename), "%s.1", logger->log_filename);
    rename(logger->log_filename, new_filename);

    create_log_directory(logger->log_filename);
    logger->log_file = fopen(logger->log_filename, "a");
}

Logger* logger_init(const char* filename, LogLevel min_level, long max_file_size, int max_files) {
    Logger* logger = (Logger*)malloc(sizeof(Logger));
    if (!logger)
        return NULL;

    logger->min_level = min_level;
    logger->max_file_size = max_file_size;
    logger->max_files = max_files;
    logger->log_filename = filename ? strdup(filename) : NULL;

    if (filename) {
        create_log_directory(filename);
        logger->log_file = fopen(filename, "a");
    } else {
        logger->log_file = NULL;
    }

    logger->tag_count = 0;
    memset(logger->enabled_tags, 0, sizeof(logger->enabled_tags));

    return logger;
}

void logger_destroy(Logger* logger) {
    if (logger) {
        if (logger->log_file) {
            fclose(logger->log_file);
        }
        if (logger->log_filename) {
            free(logger->log_filename);
        }
        free(logger);
        if (logger == global_logger) {
            global_logger = NULL;
        }
    }
}

static int is_tag_enabled(Logger* logger, const char* tag) {
    for (int i = 0; i < logger->tag_count; i++) {
        if (logger->enabled_tags[i] == (int)strtol(tag, NULL, 16)) {
            return 1;
        }
    }
    return 0;
}

void logger_enable_tag(Logger* logger, const char* tag) {
    if (logger && logger->tag_count < 256) {
        logger->enabled_tags[logger->tag_count++] = (int)strtol(tag, NULL, 16);
    }
}

void logger_disable_tag(Logger* logger, const char* tag) {
    int tag_value = (int)strtol(tag, NULL, 16);
    for (int i = 0; i < logger->tag_count; i++) {
        if (logger->enabled_tags[i] == tag_value) {
            logger->enabled_tags[i] = logger->enabled_tags[--logger->tag_count];
            break;
        }
    }
}

void log_message(Logger* logger, LogLevel level, const char* tag, const char* format, ...) {
    if (!logger || level < logger->min_level || !is_tag_enabled(logger, tag)) {
        return;
    }

    rotate_log_file(logger);

    va_list args;
    char timestamp[20];
    time_t now = time(NULL);
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", localtime(&now));

    printf("%s[%s] %s%s%s [%s]: ", COLOR_RESET, timestamp, get_level_color(level),
           get_level_name(level), COLOR_RESET, tag);
    va_start(args, format);
    vprintf(format, args);
    va_end(args);
    printf("\n");

    if (logger->log_file) {
        fprintf(logger->log_file, "[%s] %s [%s]: ", timestamp, get_level_name(level), tag);
        va_start(args, format);
        vfprintf(logger->log_file, format, args);
        va_end(args);
        fprintf(logger->log_file, "\n");
        fflush(logger->log_file);
    }
}
