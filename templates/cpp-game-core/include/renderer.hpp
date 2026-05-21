/**
 * @file renderer.hpp
 * @brief Rendering abstraction.
 */

#ifndef RENDERER_HPP
#define RENDERER_HPP

#include <cstdint>
#include <string>
#include <vector>

#include "entity.hpp"

namespace game {

/**
 * @brief Color representation (RGBA).
 */
struct Color {
    uint8_t r;
    uint8_t g;
    uint8_t b;
    uint8_t a;

    constexpr Color() : r(255), g(255), b(255), a(255) {}
    constexpr Color(uint8_t r_, uint8_t g_, uint8_t b_, uint8_t a_ = 255)
        : r(r_), g(g_), b(b_), a(a_) {}

    static constexpr Color red() { return Color{255, 0, 0}; }
    static constexpr Color green() { return Color{0, 255, 0}; }
    static constexpr Color blue() { return Color{0, 0, 255}; }
    static constexpr Color white() { return Color{255, 255, 255}; }
    static constexpr Color black() { return Color{0, 0, 0}; }
    static constexpr Color yellow() { return Color{255, 255, 0}; }
    static constexpr Color cyan() { return Color{0, 255, 255}; }
    static constexpr Color magenta() { return Color{255, 0, 255}; }
};

/**
 * @brief Rectangle shape for rendering.
 */
struct Rect {
    float x, y;
    float width, height;

    constexpr Rect() : x(0), y(0), width(0), height(0) {}
    constexpr Rect(float x_, float y_, float w_, float h_)
        : x(x_), y(y_), width(w_), height(h_) {}
};

/**
 * @brief Renderer interface.
 *
 * Provides an abstraction over the rendering backend.
 * In a real game, this would wrap OpenGL, DirectX, or Vulkan.
 * For this template, it provides a simple ASCII/text-based renderer.
 */
class Renderer {
public:
    /**
     * @brief Construct renderer.
     */
    Renderer();

    // Non-copyable, non-movable
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer(Renderer&&) = delete;
    Renderer& operator=(Renderer&&) = delete;

    ~Renderer();

    /**
     * @brief Initialize the renderer.
     * @return true if initialization succeeded.
     */
    [[nodiscard]] bool init();

    /**
     * @brief Clear the screen.
     */
    void clear();

    /**
     * @brief Draw an entity.
     * @param entity Entity to draw.
     */
    void draw_entity(const Entity& entity);

    /**
     * @brief Draw a rectangle.
     * @param rect Rectangle to draw.
     * @param color Fill color.
     */
    void draw_rect(const Rect& rect, const Color& color);

    /**
     * @brief Present the rendered frame.
     */
    void present();

    /**
     * @brief Shutdown the renderer.
     */
    void shutdown();

    /**
     * @brief Get screen dimensions.
     */
    [[nodiscard]] int width() const { return width_; }
    [[nodiscard]] int height() const { return height_; }

private:
    int width_;
    int height_;
    std::vector<Rect> draw_queue_;
    std::vector<Color> color_queue_;
};

}  // namespace game

#endif  // RENDERER_HPP