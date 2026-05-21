/**
 * @file config.hpp
 * @brief Configuration loading.
 */

#ifndef CONFIG_HPP
#define CONFIG_HPP

#include <memory>
#include <string>
#include <string_view>

namespace config {

/**
 * @brief Log level enumeration.
 */
enum class LogLevel {
    Trace,
    Debug,
    Info,
    Warn,
    Error,
    Critical
};

/**
 * @brief Service configuration structure.
 */
struct Config {
    std::string host;
    uint16_t port;
    LogLevel log_level;
    std::string version;
    bool enable_cors;
    std::string config_path;
};

/**
 * @brief Load configuration from a JSON file.
 * @param path Path to configuration file.
 * @return Configuration object or nullptr on error.
 */
std::unique_ptr<Config> load(std::string_view path);

/**
 * @brief Load configuration from environment variables.
 * @return Configuration object with defaults.
 */
std::unique_ptr<Config> load_from_env();

/**
 * @brief Get the log level as a string.
 */
const char* to_string(LogLevel level);

}  // namespace config

#endif  // CONFIG_HPP