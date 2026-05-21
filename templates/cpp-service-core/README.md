# myService - C++20 Backend Service

A modern C++20 backend service template with layered architecture:

- **Layered Architecture** - Separation of concerns (handlers, config, logging)
- **Embedded HTTP Server** - Simple select-based server (production use httplib/libhv)
- **Structured Logging** - Thread-safe logging with levels
- **Configuration** - JSON config file or environment variables
- **Sanitizers** - ASAN, UBSAN, TSAN support for debugging

## Architecture

```
src/
├── main.cpp        # Entry point, signal handling, startup
├── server.cpp      # HTTP server implementation
├── handlers.cpp    # Request handler implementations
├── config.cpp      # Configuration loading
└── logger.cpp      # Structured logging

include/
├── server.hpp      # HTTP server interface
├── handlers.hpp    # Handler declarations
├── config.hpp      # Configuration types
└── logger.hpp      # Logging interface
```

### Layer Responsibilities

| Layer | Responsibility |
|-------|----------------|
| `main.cpp` | Application entry, signal handling, DI wiring |
| `server` | HTTP server, socket management, routing |
| `handlers` | HTTP request/response logic, business rules |
| `config` | Configuration loading, environment variables |
| `logger` | Structured logging, timestamps, formatting |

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
cmake --preset asan   # AddressSanitizer
cmake --preset ubsan  # UndefinedBehaviorSanitizer
cmake --preset tsan   # ThreadSanitizer
```

### Run

```bash
# Default config
./build/debug/myService

# Custom config path
./build/debug/myService /path/to/config.json
```

### Test

```bash
cmake --preset debug
ctest --preset debug
```

## Configuration

### JSON Config File

```json
{
  "host": "0.0.0.0",
  "port": 8080,
  "log_level": "info",
  "version": "1.0.0",
  "enable_cors": false
}
```

### Environment Variables

| Variable | Description | Default |
|----------|-------------|---------|
| `HOST` | Server bind address | `0.0.0.0` |
| `PORT` | Server port | `8080` |
| `LOG_LEVEL` | Log level (trace,debug,info,warn,error,critical) | `info` |
| `ENABLE_CORS` | Enable CORS | `false` |

## API Endpoints

| Method | Path | Description |
|--------|------|-------------|
| GET | `/health` | Health check |
| GET | `/api/info` | Service information |
| POST | `/api/echo` | Echo request body |

### Example

```bash
# Health check
curl http://localhost:8080/health

# Get info
curl http://localhost:8080/api/info

# Echo test
curl -X POST http://localhost:8080/api/echo \
  -H "Content-Type: application/json" \
  -d '{"test":"data"}'
```

## Dependencies

This template has no external C++ dependencies. It uses only C++20 standard library features:

- `<thread>` - Threading
- `<atomic>` - Atomic operations
- `<format>` - Formatting
- `<fstream>` - File I/O
- `<sstream>` - String streams
- POSIX sockets - Network I/O

For production use, consider adding:
- **httplib** or **libhv** - Full-featured HTTP server
- **nlohmann/json** - JSON parsing
- **spdlog** - Advanced logging
- **Boost.ASIO** or **libuv** - Async I/O

## Platform-Specific Notes

### Linux

- Requires GCC 10+ or Clang 12+
- Uses POSIX sockets and threading
- Install: `apt install g++-10`

### macOS

- Requires Xcode 12+ or LLVM via Homebrew
- Uses POSIX sockets (BSD-compatible)
- Install: `brew install llvm`

### Windows

- Requires Visual Studio 2019 16.10+ or Clang/LLVM
- Uses Winsock2 for networking
- Use Git Bash or MSYS2 for shell scripts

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
| `debug` | Debug build, no sanitizers |
| `release` | Release build with LTO |
| `asan` | AddressSanitizer enabled |
| `ubsan` | UndefinedBehaviorSanitizer enabled |
| `tsan` | ThreadSanitizer enabled |
| `clang-tidy` | Static analysis enabled |

## Code Style

- C++20 with std::format, ranges, concepts
- RAII for resource management
- Smart pointers for dynamic allocation
- Structured bindings where appropriate
- Explicit `[[nodiscard]]`, `override`, `final`

## License

MIT License - See LICENSE file for details