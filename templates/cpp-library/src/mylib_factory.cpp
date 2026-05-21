/**
 * @file mylib_factory.cpp
 * @brief Factory pattern implementation for mylib
 */

#include "mylib/mylib.hpp"

#include <memory>
#include <new>
#include <stdexcept>
#include <utility>

namespace mylib {

/**
 * @brief Factory for creating mylib objects
 *
 * This demonstrates the factory pattern for ABI-stable object creation.
 * Using a factory function allows for:
 * - Impl pointer hiding
 * - Potential for future plugin/extension systems
 * - Memory allocation strategy control
 */
class Factory {
public:
    /**
     * @brief Create a new Context via factory
     */
    [[nodiscard]] static auto create_context() -> std::unique_ptr<Context> {
        return std::make_unique<Context>();
    }

    /**
     * @brief Create a context with custom configuration
     */
    [[nodiscard]] static auto create_context_with_config(const Config&) -> std::unique_ptr<Context> {
        auto ctx = std::make_unique<Context>();
        if (!ctx->initialize()) {
            throw std::runtime_error("Failed to initialize context");
        }
        return ctx;
    }
};

auto create_context() -> std::unique_ptr<Context> {
    return Factory::create_context();
}

}  // namespace mylib