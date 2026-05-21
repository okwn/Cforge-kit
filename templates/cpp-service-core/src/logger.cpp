/**
 * @file logger.cpp
 * @brief Structured logging implementation.
 */

#include "logger.hpp"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <format>
#include <mutex>
#include <thread>

namespace {

config::LogLevel g_min_level = config::LogLevel::Info;
std::mutex g_mutex;

const char* level_to_string(config::LogLevel level) {
    switch (level) {
        case config::LogLevel::Trace: return "TRACE";
        case config::LogLevel::Debug: return "DEBUG";
        case config::LogLevel::Info: return "INFO";
        case config::LogLevel::Warn: return "WARN";
        case config::LogLevel::Error: return "ERROR";
        case config::LogLevel::Critical: return "CRITICAL";
        default: return "INFO";
    }
}

const char* level_to_ansi(config::LogLevel level) {
    switch (level) {
        case config::LogLevel::Trace: return "\033[90m";   // Gray
        case config::LogLevel::Debug: return "\033[36m";    // Cyan
        case config::LogLevel::Info: return "\033[32m";    // Green
        case config::LogLevel::Warn: return "\033[33m";    // Yellow
        case config::LogLevel::Error: return "\033[31m";    // Red
        case config::LogLevel::Critical: return "\033[35m"; // Magenta
        default: return "\033[0m";
    }
}

const char* g_ansi_reset = "\033[0m";

std::string timestamp() {
    char buffer[32];
    time_t now = time(nullptr);
    tm local_time;
    localtime_r(&now, &local_time);
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &local_time);
    return buffer;
}

void log_message(config::LogLevel level, const char* msg, std::source_location loc) {
    if (static_cast<int>(level) < static_cast<int>(g_min_level)) {
        return;
    }

    std::lock_guard<std::mutex> lock(g_mutex);

    // Format: [LEVEL] [timestamp] [thread] message
    //          file:line function
    std::fprintf(stdout, "%s[%s]%s [%s] [%5zu] %s\n    at %s:%u in %s()\n",
                 level_to_ansi(level),
                 level_to_string(level),
                 g_ansi_reset,
                 timestamp().c_str(),
                 static_cast<unsigned long>(std::hash<std::thread::id>{}(std::this_thread::get_id())) % 100000,
                 msg,
                 loc.file_name(),
                 loc.line(),
                 loc.function_name());

    std::fflush(stdout);
}

}  // namespace

namespace logger {

void init(config::LogLevel level) {
    std::lock_guard<std::mutex> lock(g_mutex);
    g_min_level = level;
}

void trace(std::string_view msg, std::source_location loc) {
    log_message(config::LogLevel::Trace, msg.data(), loc);
}

void debug(std::string_view msg, std::source_location loc) {
    log_message(config::LogLevel::Debug, msg.data(), loc);
}

void info(std::string_view msg, std::source_location loc) {
    log_message(config::LogLevel::Info, msg.data(), loc);
}

void warn(std::string_view msg, std::source_location loc) {
    log_message(config::LogLevel::Warn, msg.data(), loc);
}

void error(std::string_view msg, std::source_location loc) {
    log_message(config::LogLevel::Error, msg.data(), loc);
}

void critical(std::string_view msg, std::source_location loc) {
    log_message(config::LogLevel::Critical, msg.data(), loc);
}

void info(const char* fmt, ...) {
    if (static_cast<int>(config::LogLevel::Info) < static_cast<int>(g_min_level)) {
        return;
    }

    va_list args;
    va_start(args, fmt);
    char buffer[1024];
    std::vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    log_message(config::LogLevel::Info, buffer, std::source_location::current());
}

void warn(const char* fmt, ...) {
    if (static_cast<int>(config::LogLevel::Warn) < static_cast<int>(g_min_level)) {
        return;
    }

    va_list args;
    va_start(args, fmt);
    char buffer[1024];
    std::vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    log_message(config::LogLevel::Warn, buffer, std::source_location::current());
}

void error(const char* fmt, ...) {
    if (static_cast<int>(config::LogLevel::Error) < static_cast<int>(g_min_level)) {
        return;
    }

    va_list args;
    va_start(args, fmt);
    char buffer[1024];
    std::vsnprintf(buffer, sizeof(buffer), fmt, args);
    va_end(args);

    log_message(config::LogLevel::Error, buffer, std::source_location::current());
}

}  // namespace logger