/**
 * @file renderer.cpp
 * @brief Renderer implementation.
 */

#include "renderer.hpp"

#include <cstdio>
#include <cstring>
#include <iostream>

namespace game {

Renderer::Renderer()
    : width_(80)
    , height_(24) {
}

Renderer::~Renderer() = default;

bool Renderer::init() {
    // Initialize ASCII framebuffer
    // In a real game, this would initialize OpenGL/DirectX/Vulkan
    std::cout << "Renderer initialized (" << width_ << "x" << height_ << ")\n";
    return true;
}

void Renderer::clear() {
    // In a real renderer, this would clear the backbuffer
    // For our ASCII renderer, we just track what needs to be drawn
    draw_queue_.clear();
    color_queue_.clear();
}

void Renderer::draw_entity(const Entity& entity) {
    if (!entity.visible) return;

    Rect rect;
    rect.x = entity.position.x - entity.size.x / 2.0f;
    rect.y = entity.position.y - entity.size.y / 2.0f;
    rect.width = entity.size.x;
    rect.height = entity.size.y;

    draw_queue_.push_back(rect);

    // Determine color based on entity type
    Color color;
    switch (entity.type) {
        case EntityType::Player:
            color = Color::cyan();
            break;
        case EntityType::Enemy:
            color = Color::red();
            break;
        case EntityType::Projectile:
            color = Color::yellow();
            break;
        case EntityType::Pickup:
            color = Color::green();
            break;
        default:
            color = Color::white();
            break;
    }
    color_queue_.push_back(color);
}

void Renderer::draw_rect(const Rect& rect, const Color& color) {
    draw_queue_.push_back(rect);
    color_queue_.push_back(color);
}

void Renderer::present() {
    // In a real game, this would swap buffers
    // For our ASCII renderer, we just print a frame indicator
    static int frame_num = 0;
    frame_num++;

    // Simple ASCII representation of the scene
    std::printf("\n--- Frame %d ---\n", frame_num);
    std::printf("Render queue size: %zu rectangles\n", draw_queue_.size());

    // Print entity info
    for (size_t i = 0; i < draw_queue_.size() && i < color_queue_.size(); ++i) {
        const auto& rect = draw_queue_[i];
        const auto& color = color_queue_[i];
        std::printf("  Rect at (%.1f, %.1f) size (%.1f x %.1f) color #%02X%02X%02X\n",
                    rect.x, rect.y, rect.width, rect.height,
                    color.r, color.g, color.b);
    }

    std::fflush(stdout);
}

void Renderer::shutdown() {
    draw_queue_.clear();
    color_queue_.clear();
    std::cout << "Renderer shutdown\n";
}

}  // namespace game