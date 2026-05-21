/**
 * @file entity.hpp
 * @brief Entity/component sketch for game objects.
 */

#ifndef ENTITY_HPP
#define ENTITY_HPP

#include <cmath>
#include <cstdint>
#include <string>

namespace game {

/**
 * @brief Entity ID type.
 */
using EntityId = uint64_t;

/**
 * @brief Vector2D for positions and velocities.
 */
struct Vec2 {
    float x;
    float y;

    constexpr Vec2() : x(0.0f), y(0.0f) {}
    constexpr Vec2(float x_, float y_) : x(x_), y(y_) {}

    Vec2 operator+(const Vec2& other) const {
        return Vec2{x + other.x, y + other.y};
    }

    Vec2 operator-(const Vec2& other) const {
        return Vec2{x - other.x, y - other.y};
    }

    Vec2 operator*(float scalar) const {
        return Vec2{x * scalar, y * scalar};
    }

    Vec2& operator+=(const Vec2& other) {
        x += other.x;
        y += other.y;
        return *this;
    }

    Vec2& operator*=(float scalar) {
        x *= scalar;
        y *= scalar;
        return *this;
    }

    [[nodiscard]] float length() const {
        return sqrtf(x * x + y * y);
    }

    [[nodiscard]] Vec2 normalized() const {
        float len = length();
        if (len > 0.0f) {
            return Vec2{x / len, y / len};
        }
        return Vec2{0.0f, 0.0f};
    }
};

/**
 * @brief Entity entity type enumeration.
 */
enum class EntityType {
    Player,
    Enemy,
    Projectile,
    Pickup,
    Static,
    Other
};

/**
 * @brief Entity class representing a game object.
 *
 * Uses a Component pattern where all data is stored directly in the entity.
 * For larger games, consider separating into entity-component-system (ECS).
 */
struct Entity {
    EntityId id;               // Unique identifier
    EntityType type;           // Type of entity
    std::string name;         // Human-readable name

    // Transform
    Vec2 position;
    Vec2 velocity;
    float rotation;            // Rotation in radians

    // Dimensions
    Vec2 size;

    // Properties
    int health;                // Current health (0 = dead)
    int max_health;           // Maximum health
    float mass;                // Mass for physics

    // State flags
    bool alive;                // Is entity alive
    bool visible;             // Should be rendered
    bool collidable;          // Participates in collision

    /**
     * @brief Default constructor.
     */
    constexpr Entity()
        : id(0)
        , type(EntityType::Other)
        , position()
        , velocity()
        , rotation(0.0f)
        , size()
        , health(100)
        , max_health(100)
        , mass(1.0f)
        , alive(true)
        , visible(true)
        , collidable(true) {
    }

    /**
     * @brief Check if entity can be considered equal.
     */
    [[nodiscard]] bool is_alive() const { return alive && health > 0; }

    /**
     * @brief Apply damage to entity.
     * @param amount Damage amount.
     * @return true if entity died from damage.
     */
    bool apply_damage(int amount) {
        health -= amount;
        if (health <= 0) {
            health = 0;
            alive = false;
            return true;
        }
        return false;
    }

    /**
     * @brief Heal entity.
     * @param amount Amount to heal.
     */
    void heal(int amount) {
        health += amount;
        if (health > max_health) {
            health = max_health;
        }
    }

    /**
     * @brief Get bounding box for collision.
     */
    [[nodiscard]] Vec2 get_min() const {
        return Vec2{position.x - size.x / 2.0f, position.y - size.y / 2.0f};
    }

    [[nodiscard]] Vec2 get_max() const {
        return Vec2{position.x + size.x / 2.0f, position.y + size.y / 2.0f};
    }

    /**
     * @brief Check if two entities overlap (AABB collision).
     */
    [[nodiscard]] bool overlaps(const Entity& other) const {
        auto min1 = get_min();
        auto max1 = get_max();
        auto min2 = other.get_min();
        auto max2 = other.get_max();

        return !(max1.x < min2.x || max2.x < min1.x ||
                 max1.y < min2.y || max2.y < min1.y);
    }

    /**
     * @brief Get distance to another entity.
     */
    [[nodiscard]] float distance_to(const Entity& other) const {
        return (position - other.position).length();
    }

    /**
     * @brief Get direction to another entity.
     */
    [[nodiscard]] Vec2 direction_to(const Entity& other) const {
        return (other.position - position).normalized();
    }
};

}  // namespace game

#endif  // ENTITY_HPP