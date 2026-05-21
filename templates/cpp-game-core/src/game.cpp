/**
 * @file game.cpp
 * @brief Game implementation.
 */

#include "game.hpp"

#include <iostream>

namespace {

// Fixed timestep for physics updates (60 Hz)
constexpr double FIXED_DT = 1.0 / 60.0;

}  // namespace

namespace game {

Game::Game()
    : next_entity_id_(1)
    , frame_count_(0)
    , state_(GameState::Uninitialized)
    , renderer_(nullptr)
    , accumulator_(0.0) {
}

bool Game::init() {
    if (state_ != GameState::Uninitialized) {
        std::cerr << "Game already initialized\n";
        return false;
    }

    state_ = GameState::Initializing;

    // Create renderer
    renderer_ = std::make_unique<Renderer>();
    if (!renderer_->init()) {
        std::cerr << "Failed to initialize renderer\n";
        return false;
    }

    // Create some demo entities
    auto player_id = create_entity();
    if (auto* player = get_entity(player_id)) {
        player->position = {100.0f, 100.0f};
        player->velocity = {0.0f, 0.0f};
        player->size = {32.0f, 32.0f};
        player->health = 100;
        player->name = "Player";
    }

    auto enemy_id = create_entity();
    if (auto* enemy = get_entity(enemy_id)) {
        enemy->position = {400.0f, 200.0f};
        enemy->velocity = {-50.0f, 0.0f};
        enemy->size = {24.0f, 24.0f};
        enemy->health = 50;
        enemy->name = "Enemy";
    }

    state_ = GameState::Running;
    return true;
}

void Game::process_events() {
    // Placeholder for input handling
    // In a real game, this would poll for input events
}

void Game::update(double dt) {
    if (state_ != GameState::Running) {
        return;
    }

    accumulator_ += dt;

    // Fixed timestep updates
    while (accumulator_ >= FIXED_DT) {
        // Update all entities
        for (auto& [id, entry] : entities_) {
            if (!entry.alive) continue;

            // Apply gravity
            entry.entity.velocity.y += 200.0f * FIXED_DT;

            // Update position
            entry.entity.position.x += entry.entity.velocity.x * FIXED_DT;
            entry.entity.position.y += entry.entity.velocity.y * FIXED_DT;

            // Simple boundary check
            constexpr float WORLD_WIDTH = 800.0f;
            constexpr float WORLD_HEIGHT = 600.0f;

            if (entry.entity.position.y > WORLD_HEIGHT) {
                entry.entity.position.y = WORLD_HEIGHT;
                entry.entity.velocity.y = 0.0f;
            }
            if (entry.entity.position.x < 0.0f) {
                entry.entity.position.x = 0.0f;
                entry.entity.velocity.x *= -1.0f;
            }
            if (entry.entity.position.x > WORLD_WIDTH) {
                entry.entity.position.x = WORLD_WIDTH;
                entry.entity.velocity.x *= -1.0f;
            }
        }

        accumulator_ -= FIXED_DT;
    }

    frame_count_++;
}

void Game::render() {
    if (!renderer_) return;

    renderer_->clear();

    // Render all alive entities
    for (const auto& [id, entry] : entities_) {
        if (!entry.alive) continue;
        renderer_->draw_entity(entry.entity);
    }

    renderer_->present();
}

void Game::shutdown() {
    if (state_ == GameState::Shutdown) {
        return;
    }

    state_ = GameState::Shutdown;

    // Clean up entities
    entities_.clear();

    // Shutdown renderer
    if (renderer_) {
        renderer_->shutdown();
        renderer_.reset();
    }

    frame_count_ = 0;
}

bool Game::is_running() const {
    return state_ == GameState::Running || state_ == GameState::Paused;
}

void Game::pause() {
    if (state_ == GameState::Running) {
        state_ = GameState::Paused;
        std::cout << "Game paused\n";
    }
}

void Game::resume() {
    if (state_ == GameState::Paused) {
        state_ = GameState::Running;
        std::cout << "Game resumed\n";
    }
}

GameState Game::state() const {
    return state_;
}

uint64_t Game::get_frame_count() const {
    return frame_count_;
}

size_t Game::get_entity_count() const {
    size_t count = 0;
    for (const auto& [id, entry] : entities_) {
        if (entry.alive) count++;
    }
    return count;
}

EntityId Game::create_entity() {
    EntityId id = next_entity_id_++;
    entities_[id] = EntityEntry{Entity{}, true};
    entities_[id].entity.id = id;
    return id;
}

bool Game::destroy_entity(EntityId id) {
    auto it = entities_.find(id);
    if (it != entities_.end()) {
        it->second.alive = false;
        return true;
    }
    return false;
}

Entity* Game::get_entity(EntityId id) {
    auto it = entities_.find(id);
    if (it != entities_.end() && it->second.alive) {
        return &it->second.entity;
    }
    return nullptr;
}

}  // namespace game