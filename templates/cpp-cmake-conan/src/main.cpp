#include <iostream>
#include <nlohmann/json.hpp>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <memory>
#include <vector>
#include <string>

// Simulated configuration structure
struct AppConfig {
    std::string name;
    int version_major;
    int version_minor;
    bool debug_mode;
    std::vector<std::string> features;
};

AppConfig load_config() {
    // Demonstrate nlohmann_json usage
    nlohmann::json j;
    j["name"] = "myapp";
    j["version_major"] = 1;
    j["version_minor"] = 0;
    j["debug_mode"] = true;
    j["features"] = {"logging", "json", "modules"};

    AppConfig cfg;
    cfg.name = j.at("name").get<std::string>();
    cfg.version_major = j.at("version_major").get<int>();
    cfg.version_minor = j.at("version_minor").get<int>();
    cfg.debug_mode = j.at("debug_mode").get<bool>();
    cfg.features = j.at("features").get<std::vector<std::string>>();
    return cfg;
}

void setup_logging(bool debug_mode) {
    auto console = spdlog::stdout_color_mt("console");
    console->set_level(debug_mode ? spdlog::level::debug : spdlog::level::info);
    console->set_pattern("%^[%T] [%n] [%l] %v%$");

    spdlog::info("Application starting");
    spdlog::debug("Debug logging enabled");
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    auto config = load_config();

    setup_logging(config.debug_mode);

    spdlog::info("{} v{}.{} starting",
                 config.name,
                 config.version_major,
                 config.version_minor);

    spdlog::info("Available features:");
    for (const auto& feature : config.features) {
        spdlog::info("  - {}", feature);
    }

    // Demonstrate JSON serialization
    nlohmann::json j = config;
    spdlog::debug("Config as JSON: {}", j.dump(2));

    spdlog::info("Application exiting normally");
    return 0;
}