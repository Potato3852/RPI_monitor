#include "logger.h"
#include <stdarg.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>

static FILE* log_file = NULL;
static LogLevel current_level = LOG_INFO;

void logger_init(const char* filename, LogLevel min_level) {
    if(log_file) fclose(log_file);

    log_file = fopen(filename, "a");
    if(!log_file) {
        log_file = stderr;
    }

    current_level = min_level;

    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    char time_buf[26];
    strftime(time_buf, 26, "%Y-%m-%d %H:%M:%S", tm_info);

    fprintf(log_file, "\n=== RPi Monitor started at %s ===\n", time_buf);
    fflush(log_file);
}

const char* level_to_string(LogLevel level) {
    switch(level) {
        case LOG_DEBUG:   return "DEBUG";
        case LOG_INFO:    return "INFO";
        case LOG_WARNING: return "WARN";
        case LOG_ERROR:   return "ERROR";
        case LOG_CRITICAL:return "CRITICAL";
        default:          return "UNKNOWN";
    }
}

void log_message(LogLevel level, const char* format, ...) {
    if(level < current_level) return;
    if(!log_file) log_file = stderr;

    time_t now = time(NULL);
    struct tm* tm_info = localtime(&now);
    char time_buf[20];
    strftime(time_buf, 20, "%H:%M:%S", tm_info);

    fprintf(log_file, "[%s] %s: ", time_buf, level_to_string(level));

    va_list args;
    va_start(args, format);
    vfprintf(log_file, format, args);
    va_end(args);

    fprintf(log_file, "\n");
    fflush(log_file);
}