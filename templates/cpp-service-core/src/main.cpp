/**
 * @file main.cpp
 * @brief Service entry point.
 */

#include <csignal>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <atomic>

#include "config.hpp"
#include "logger.hpp"
#include "server.hpp"

namespace {

// Global flag for graceful shutdown
std::atomic<bool> g_running{true};

void signal_handler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        logger::info("Received signal {}, initiating graceful shutdown...", signal);
        g_running = false;
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    // Parse command line
    std::string config_path = "config.json";
    if (argc > 1) {
        config_path = argv[1];
    }

    // Load configuration
    auto config = config::load(config_path);
    if (!config) {
        std::cerr << "Failed to load configuration from: " << config_path << "\n";
        return EXIT_FAILURE;
    }

    // Initialize logger
    logger::init(config->log_level);
    logger::info("myService v{} starting...", config->version);
    logger::info("Server will listen on {}:{}", config->host, config->port);

    // Register signal handlers
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    // Create and start server
    server::Server srv(*config);

    // Start server in background thread
    std::thread server_thread([&srv]() {
        if (!srv.start()) {
            logger::error("Server failed to start");
            g_running = false;
        }
    });

    // Wait for shutdown signal
    while (g_running.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    // Graceful shutdown
    logger::info("Shutting down server...");
    srv.stop();

    if (server_thread.joinable()) {
        server_thread.join();
    }

    logger::info("myService stopped");
    return EXIT_SUCCESS;
}