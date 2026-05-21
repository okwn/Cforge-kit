/**
 * @file game.hpp
 * @brief Game state, update, and render interface.
 */

#ifndef GAME_HPP
#define GAME_HPP

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "entity.hpp"
#include "renderer.hpp"

namespace game {

/**
 * @brief Game state enumeration.
 */
enum class GameState {
    Uninitialized,
    Initializing,
    Running,
    Paused,
    Shutdown
};

/**
 * @brief Main game class.
 *
 * Manages the game loop, entities, and overall game state.
 * Follows a simple Entity-Component pattern.
 */
class Game {
public:
    /**
     * @brief Construct game with default settings.
     */
    Game();

    // Non-copyable, non-movable
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
    Game(Game&&) = delete;
    Game& operator=(Game&&) = delete;

    ~Game() = default;

    /**
     * @brief Initialize the game.
     * @return true if initialization succeeded.
     */
    [[nodiscard]] bool init();

    /**
     * @brief Process game events (input, etc).
     */
    void process_events();

    /**
     * @brief Update game state by delta time.
     * @param dt Delta time in seconds.
     */
    void update(double dt);

    /**
     * @brief Render the current frame.
     */
    void render();

    /**
     * @brief Shutdown the game and release resources.
     */
    void shutdown();

    /**
     * @brief Check if game is running.
     */
    [[nodiscard]] bool is_running() const;

    /**
     * @brief Pause the game.
     */
    void pause();

    /**
     * @brief Resume the game.
     */
    void resume();

    /**
     * @brief Get current game state.
     */
    [[nodiscard]] GameState state() const;

    /**
     * @brief Get total frames rendered.
     */
    [[nodiscard]] uint64_t get_frame_count() const;

    /**
     * @brief Get current entity count.
     */
    [[nodiscard]] size_t get_entity_count() const;

    /**
     * @brief Create a new entity.
     * @return Handle to the created entity.
     */
    EntityId create_entity();

    /**
     * @brief Destroy an entity.
     * @param id Entity to destroy.
     * @return true if entity was found and destroyed.
     */
    bool destroy_entity(EntityId id);

    /**
     * @brief Get an entity by ID.
     * @param id Entity ID.
     * @return Pointer to entity or nullptr.
     */
    [[nodiscard]] Entity* get_entity(EntityId id);

private:
    // Entity storage
    struct EntityEntry {
        Entity entity;
        bool alive;
    };

    std::unordered_map<EntityId, EntityEntry> entities_;
    EntityId next_entity_id_;
    uint64_t frame_count_;
    GameState state_;
    std::unique_ptr<Renderer> renderer_;
    double accumulator_;  // For fixed timestep updates
};

}  // namespace game

#endif  // GAME_HPP