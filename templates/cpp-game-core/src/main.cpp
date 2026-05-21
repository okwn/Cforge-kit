/**
 * @file main.cpp
 * @brief Game entry point and main loop.
 */

#include <csignal>
#include <cstdlib>
#include <iostream>
#include <thread>
#include <atomic>

#include "game.hpp"
#include "renderer.hpp"

namespace {

// Signal handler for graceful shutdown
std::atomic<bool> g_running{true};

void signal_handler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        std::cout << "\nShutdown requested...\n";
        g_running = false;
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    std::cout << "myGame v1.0.0 - C++20 Game Template\n";
    std::cout << "===================================\n\n";

    // Register signal handlers
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    // Parse command line arguments
    bool headless = false;
    int target_fps = 60;
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--headless" || arg == "-h") {
            headless = true;
        } else if (arg == "--fps" && i + 1 < argc) {
            target_fps = std::atoi(argv[++i]);
        } else if (arg == "--help") {
            std::cout << "Usage: " << argv[0] << " [options]\n";
            std::cout << "Options:\n";
            std::cout << "  --headless, -h   Run without graphics (headless mode)\n";
            std::cout << "  --fps <n>        Target FPS (default: 60)\n";
            std::cout << "  --help           Show this help\n";
            return EXIT_SUCCESS;
        }
    }

    if (headless) {
        std::cout << "Running in headless mode (no graphics)\n";
    }

    // Create game instance
    game::Game game;
    if (!game.init()) {
        std::cerr << "Failed to initialize game\n";
        return EXIT_FAILURE;
    }

    std::cout << "Game initialized successfully\n";
    std::cout << "Target FPS: " << target_fps << "\n\n";

    // Main game loop
    using clock = std::chrono::high_resolution_clock;
    auto last_time = clock::now();
    auto frame_duration = std::chrono::milliseconds(1000 / target_fps);

    while (g_running.load() && game.is_running()) {
        auto frame_start = clock::now();

        // Calculate delta time
        auto current_time = clock::now();
        std::chrono::duration<double> dt = current_time - last_time;
        last_time = current_time;

        // Process game events (placeholder - would normally be input handling)
        game.process_events();

        // Update game state
        game.update(dt.count());

        // Render (skip in headless mode)
        if (!headless) {
            game.render();
        }

        // Frame timing
        auto frame_end = clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(frame_end - frame_start);
        if (elapsed < frame_duration) {
            std::this_thread::sleep_for(frame_duration - elapsed);
        }

        // Print debug info every second (headless mode)
        if (headless && game.get_frame_count() % target_fps == 0) {
            std::cout << "Frames: " << game.get_frame_count()
                      << " | Entities: " << game.get_entity_count() << "\n";
        }
    }

    std::cout << "\nShutting down game...\n";
    game.shutdown();
    std::cout << "Game shutdown complete\n";

    return EXIT_SUCCESS;
}