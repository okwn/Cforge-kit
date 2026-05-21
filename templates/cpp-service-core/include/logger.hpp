/**
 * @file logger.hpp
 * @brief Structured logging interface.
 */

#ifndef LOGGER_HPP
#define LOGGER_HPP

#include <source_location>
#include <string_view>

#include "config.hpp"

namespace logger {

/**
 * @brief Initialize the logger with a minimum log level.
 * @param level Minimum level to log.
 */
void init(config::LogLevel level);

/**
 * @brief Log a trace message.
 * @param msg Message to log.
 * @param loc Source location.
 */
void trace(std::string_view msg, std::source_location loc = std::source_location::current());

/**
 * @brief Log a debug message.
 * @param msg Message to log.
 * @param loc Source location.
 */
void debug(std::string_view msg, std::source_location loc = std::source_location::current());

/**
 * @brief Log an info message.
 * @param msg Message to log.
 * @param loc Source location.
 */
void info(std::string_view msg, std::source_location loc = std::source_location::current());

/**
 * @brief Log a warning message.
 * @param msg Message to log.
 * @param loc Source location.
 */
void warn(std::string_view msg, std::source_location loc = std::source_location::current());

/**
 * @brief Log an error message.
 * @param msg Message to log.
 * @param loc Source location.
 */
void error(std::string_view msg, std::source_location loc = std::source_location::current());

/**
 * @brief Log a critical message.
 * @param msg Message to log.
 * @param loc Source location.
 */
void critical(std::string_view msg, std::source_location loc = std::source_location::current());

// Formatted logging helpers
void info(const char* fmt, ...);
void warn(const char* fmt, ...);
void error(const char* fmt, ...);

}  // namespace logger

#endif  // LOGGER_HPP