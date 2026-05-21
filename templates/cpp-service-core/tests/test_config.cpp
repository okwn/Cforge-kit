/**
 * @file test_config.cpp
 * @brief Tests for configuration loading.
 */

#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>
#include <config.hpp>
#include <cstdio>
#include <cstring>

TEST_CASE("load parses valid JSON config") {
    // Create a temporary config file
    const char* temp_path = "/tmp/test_config_XXXXXX";
    int fd = mkstemp(const_cast<char*>(temp_path));
    REQUIRE(fd >= 0);

    const char* config_content = R"({
        "host": "127.0.0.1",
        "port": 9000,
        "log_level": "debug",
        "version": "2.0.0",
        "enable_cors": true
    })";

    write(fd, config_content, strlen(config_content));
    close(fd);

    auto cfg = config::load(temp_path);

    REQUIRE(cfg != nullptr);
    CHECK(cfg->host == "127.0.0.1");
    CHECK(cfg->port == 9000);
    CHECK(cfg->log_level == config::LogLevel::Debug);
    CHECK(cfg->version == "2.0.0");
    CHECK(cfg->enable_cors == true);

    unlink(temp_path);
}

TEST_CASE("load uses defaults for missing fields") {
    const char* temp_path = "/tmp/test_config_XXXXXX";
    int fd = mkstemp(const_cast<char*>(temp_path));
    REQUIRE(fd >= 0);

    const char* config_content = R"({"port": 3000})";

    write(fd, config_content, strlen(config_content));
    close(fd);

    auto cfg = config::load(temp_path);

    REQUIRE(cfg != nullptr);
    CHECK(cfg->host == "0.0.0.0");  // default
    CHECK(cfg->port == 3000);
    CHECK(cfg->log_level == config::LogLevel::Info);  // default
    CHECK(cfg->version == "1.0.0");  // default
    CHECK(cfg->enable_cors == false);  // default

    unlink(temp_path);
}

TEST_CASE("load returns nullptr for non-existent file") {
    auto cfg = config::load("/nonexistent/path/config.json");
    CHECK(cfg == nullptr);
}

TEST_CASE("load parses log_level correctly") {
    const char* temp_path = "/tmp/test_config_XXXXXX";
    int fd = mkstemp(const_cast<char*>(temp_path));
    REQUIRE(fd >= 0);

    const char* config_content = R"({"log_level": "error"})";
    write(fd, config_content, strlen(config_content));
    close(fd);

    auto cfg = config::load(temp_path);
    REQUIRE(cfg != nullptr);
    CHECK(cfg->log_level == config::LogLevel::Error);

    unlink(temp_path);
}

TEST_CASE("load_from_env uses environment variables") {
    // This test only passes if env vars are set
    // In normal testing, we'd use a mock or subprocess
    SUBCASE("host from env") {
        // Skip if not in a controlled environment
        if (std::getenv("MYSERVICE_TEST_HOST") == nullptr) {
            return;
        }
        auto cfg = config::load_from_env();
        CHECK(cfg->host == std::getenv("MYSERVICE_TEST_HOST"));
    }
}

TEST_CASE("to_string returns correct strings") {
    CHECK(strcmp(config::to_string(config::LogLevel::Trace), "trace") == 0);
    CHECK(strcmp(config::to_string(config::LogLevel::Debug), "debug") == 0);
    CHECK(strcmp(config::to_string(config::LogLevel::Info), "info") == 0);
    CHECK(strcmp(config::to_string(config::LogLevel::Warn), "warn") == 0);
    CHECK(strcmp(config::to_string(config::LogLevel::Error), "error") == 0);
    CHECK(strcmp(config::to_string(config::LogLevel::Critical), "critical") == 0);
}