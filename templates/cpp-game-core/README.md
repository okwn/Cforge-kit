# myGame - C++20 Game Project

A modern C++20 game project template featuring:

- **Game Loop** - Fixed timestep update with variable render
- **Entity System** - Simple entity with position, velocity, health
- **Renderer Abstraction** - ASCII/text-based renderer (replaceable with OpenGL/DX/Vulkan)
- **ECS Pattern** - Entity-Component sketch for game objects
- **Sanitizers** - ASAN support for memory debugging

## Architecture

```
src/
├── main.cpp       # Entry point, game loop, signal handling
├── game.cpp       # Game state management, entity management
├── entity.cpp     # Entity implementation
└── renderer.cpp   # Rendering abstraction

include/
├── game.hpp       # Game class, game state
├── entity.hpp     # Entity struct, Vec2, collision
└── renderer.hpp   # Renderer interface
```

### Game Loop Architecture

```
┌─────────────────────────────────────┐
│           Game Loop                 │
├─────────────────────────────────────┤
│  1. process_events()               │
│     - Input handling (placeholder)   │
├─────────────────────────────────────┤
│  2. update(dt)                      │
│     - Fixed timestep physics        │
│     - Entity updates                │
│     - Collision detection            │
├─────────────────────────────────────┤
│  3. render()                        │
│     - Clear backbuffer              │
│     - Draw entities                 │
│     - Present (swap buffers)        │
└─────────────────────────────────────┘
```

### Entity-Component Pattern

```
Entity {
    id, name, type
    position, velocity, rotation
    size
    health, max_health, mass
    alive, visible, collidable
}
```

For larger games, consider a full ECS architecture:
- **Entities** - Just IDs
- **Components** - Pure data (Position, Velocity, Renderable)
- **Systems** - Logic (PhysicsSystem, RenderSystem)

## Quick Start

### Build

```bash
# Debug build
cmake --preset debug
cmake --build --preset debug

# Release build
cmake --preset release
cmake --build --preset release

# With sanitizers
cmake --preset asan
cmake --build --preset asan
```

### Run

```bash
# Normal mode (prints ASCII debug info)
./build/debug/myGame

# Headless mode (no graphics)
./build/debug/myGame --headless

# Help
./build/debug/myGame --help
```

### Test

```bash
cmake --preset debug
ctest --preset debug
```

## Usage Examples

### Creating Entities

```cpp
#include "game.hpp"

game::Game game;
game.init();

// Create an entity
game::EntityId id = game.create_entity();
if (auto* entity = game.get_entity(id)) {
    entity->position = {100.0f, 200.0f};
    entity->velocity = {50.0f, 0.0f};
    entity->health = 100;
    entity->type = game::EntityType::Player;
}
```

### Destroying Entities

```cpp
game::EntityId id = /* ... */;
if (game.destroy_entity(id)) {
    std::cout << "Entity destroyed\n";
}
```

### Collision Detection

```cpp
game::Entity a, b;
// ... set up entities ...

if (a.overlaps(b)) {
    std::cout << "Collision detected!\n";
}
```

### Custom Renderer

Replace the ASCII renderer in `renderer.cpp` with your graphics backend:

```cpp
// OpenGL example (requires external library)
void Renderer::draw_entity(const Entity& entity) {
    glColor3f(1.0f, 0.0f, 0.0f);
    glRectf(entity.position.x - entity.size.x / 2,
            entity.position.y - entity.size.y / 2,
            entity.position.x + entity.size.x / 2,
            entity.position.y + entity.size.y / 2);
}
```

## Platform-Specific Notes

### Linux

- Requires GCC 10+ or Clang 12+
- Install: `apt install g++-10`

### macOS

- Requires Xcode 12+ or LLVM via Homebrew
- Install: `brew install llvm`

### Windows

- Requires Visual Studio 2019 16.10+ or Clang/LLVM
- Use Git Bash or MSYS2 for shell scripts
- Game loop uses `std::thread::sleep_for` (adjust for higher precision)

## Compiler Support

| Compiler | Minimum Version |
|----------|-----------------|
| GCC | 10.0 |
| Clang | 12.0 |
| MSVC | 19.28 |
| Apple Clang | 12.0 |

## Build Presets

| Preset | Description |
|--------|-------------|
| `debug` | Debug build with symbols |
| `release` | Release build with LTO |
| `asan` | AddressSanitizer enabled |
| `clang-tidy` | Static analysis enabled |

## Code Style

- C++20 with concepts, ranges where appropriate
- RAII for resource management
- No raw `new/delete` in application code
- Smart pointers for dynamic allocation
- Explicit `[[nodiscard]]`, `override`, `final`
- Structured bindings where appropriate

## Key Features

### Fixed Timestep Physics

```cpp
constexpr double FIXED_DT = 1.0 / 60.0;  // 60 Hz physics
double accumulator = 0.0;

while (running) {
    accumulator += dt;
    while (accumulator >= FIXED_DT) {
        update_physics(FIXED_DT);  // Fixed update
        accumulator -= FIXED_DT;
    }
    render();  // Variable render
}
```

### Simple AABB Collision

```cpp
bool Entity::overlaps(const Entity& other) const {
    return !(max1.x < min2.x || max2.x < min1.x ||
             max1.y < min2.y || max2.y < min1.y);
}
```

### Entity State Machine

```cpp
enum class GameState {
    Uninitialized,
    Initializing,
    Running,
    Paused,
    Shutdown
};
```

## License

MIT License - See LICENSE file for details