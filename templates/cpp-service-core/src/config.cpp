/**
 * @file config.cpp
 * @brief Configuration loading implementation.
 */

#include "config.hpp"

#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <sstream>

namespace config {

namespace {

// Trivial JSON parsing (no external dependencies)
std::string parse_string(const std::string& json, std::size_t& pos) {
    // Skip whitespace
    while (pos < json.size() && std::isspace(json[pos])) pos++;
    if (pos >= json.size() || json[pos] != '"') return {};

    pos++;  // skip opening "
    std::string result;
    while (pos < json.size() && json[pos] != '"') {
        if (json[pos] == '\\' && pos + 1 < json.size()) {
            pos++;
            switch (json[pos]) {
                case 'n': result += '\n'; break;
                case 'r': result += '\r'; break;
                case 't': result += '\t'; break;
                case '\\': result += '\\'; break;
                case '"': result += '"'; break;
                default: result += json[pos]; break;
            }
        } else {
            result += json[pos];
        }
        pos++;
    }
    if (pos < json.size()) pos++;  // skip closing "
    return result;
}

int parse_int(const std::string& json, std::size_t& pos) {
    // Skip whitespace
    while (pos < json.size() && std::isspace(json[pos])) pos++;
    int sign = 1;
    if (pos < json.size() && json[pos] == '-') {
        sign = -1;
        pos++;
    }
    int result = 0;
    while (pos < json.size() && std::isdigit(json[pos])) {
        result = result * 10 + (json[pos] - '0');
        pos++;
    }
    return sign * result;
}

bool parse_bool(const std::string& json, std::size_t& pos) {
    // Skip whitespace
    while (pos < json.size() && std::isspace(json[pos])) pos++;
    if (json.compare(pos, 4, "true") == 0) {
        pos += 4;
        return true;
    }
    if (json.compare(pos, 5, "false") == 0) {
        pos += 5;
        return false;
    }
    return false;
}

void skip_whitespace(const std::string& json, std::size_t& pos) {
    while (pos < json.size() && std::isspace(json[pos])) pos++;
}

}  // namespace

const char* to_string(LogLevel level) {
    switch (level) {
        case LogLevel::Trace: return "trace";
        case LogLevel::Debug: return "debug";
        case LogLevel::Info: return "info";
        case LogLevel::Warn: return "warn";
        case LogLevel::Error: return "error";
        case LogLevel::Critical: return "critical";
        default: return "info";
    }
}

std::unique_ptr<Config> load(std::string_view path) {
    std::ifstream file(static_cast<std::string>(path));
    if (!file) {
        std::cerr << "Failed to open config file: " << path << "\n";
        return nullptr;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string json = buffer.str();

    auto config = std::make_unique<Config>();
    config->config_path = static_cast<std::string>(path);

    // Set defaults
    config->host = "0.0.0.0";
    config->port = 8080;
    config->log_level = LogLevel::Info;
    config->version = "1.0.0";
    config->enable_cors = false;

    // Parse JSON (simple key-value extraction)
    std::size_t pos = 0;
    while (pos < json.size()) {
        skip_whitespace(json, pos);
        if (pos >= json.size() || json[pos] != '"') break;

        std::string key = parse_string(json, pos);
        skip_whitespace(json, pos);
        if (pos >= json.size() || json[pos] != ':') break;
        pos++;
        skip_whitespace(json, pos);

        if (key == "host") {
            config->host = parse_string(json, pos);
        } else if (key == "port") {
            config->port = static_cast<uint16_t>(parse_int(json, pos));
        } else if (key == "log_level") {
            std::string level_str = parse_string(json, pos);
            if (level_str == "trace") config->log_level = LogLevel::Trace;
            else if (level_str == "debug") config->log_level = LogLevel::Debug;
            else if (level_str == "warn") config->log_level = LogLevel::Warn;
            else if (level_str == "error") config->log_level = LogLevel::Error;
            else if (level_str == "critical") config->log_level = LogLevel::Critical;
            else config->log_level = LogLevel::Info;
        } else if (key == "version") {
            config->version = parse_string(json, pos);
        } else if (key == "enable_cors") {
            config->enable_cors = parse_bool(json, pos);
        } else {
            // Skip unknown value
            parse_string(json, pos);
        }
    }

    return config;
}

std::unique_ptr<Config> load_from_env() {
    auto config = std::make_unique<Config>();

    config->host = std::getenv("HOST") ?: "0.0.0.0";

    if (const char* port_str = std::getenv("PORT")) {
        config->port = static_cast<uint16_t>(std::atoi(port_str));
    } else {
        config->port = 8080;
    }

    if (const char* log_str = std::getenv("LOG_LEVEL")) {
        if (strcmp(log_str, "trace") == 0) config->log_level = LogLevel::Trace;
        else if (strcmp(log_str, "debug") == 0) config->log_level = LogLevel::Debug;
        else if (strcmp(log_str, "warn") == 0) config->log_level = LogLevel::Warn;
        else if (strcmp(log_str, "error") == 0) config->log_level = LogLevel::Error;
        else if (strcmp(log_str, "critical") == 0) config->log_level = LogLevel::Critical;
        else config->log_level = LogLevel::Info;
    } else {
        config->log_level = LogLevel::Info;
    }

    config->version = "1.0.0";
    config->enable_cors = std::getenv("ENABLE_CORS") != nullptr;
    config->config_path = "<environment>";

    return config;
}

}  // namespace config