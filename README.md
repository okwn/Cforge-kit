# CForge Kit

> Safe, efficient C/C++ project scaffolding with built-in MCP tools and quality gates.

[![npm version](https://img.shields.io/npm/v/cforge-kit)](https://www.npmjs.com/package/cforge-kit)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Node.js >=18](https://img.shields.io/badge/node-%3E%3D18.0.0-brightgreen)](https://nodejs.org)

## What is CForge Kit?

CForge Kit (CFK) is a developer toolkit for C/C++ projects that provides:

- **MCP Server** — 9 tools for AI-assisted C/C++ development
- **CLI** — 11 commands for project scaffolding, inspection, and analysis
- **Templates** — 12 production-ready C/C++ project templates
- **Rule Packs** — 8 static analysis configurations (clang-tidy, cppcheck, secure coding)

## Quick Start

### Install

```bash
npm install -g cforge-kit
```

### CLI Usage

```bash
# Check your development environment
cfk doctor

# List available templates
cfk templates

# Get a stack recommendation
cfk recommend --language c --project-type cli

# Initialize a project
cfk init my-project --template c-cli --write

# Inspect an existing project
cfk inspect ./my-project --json
```

### MCP Server (for AI coding assistants)

```json
{
  "mcpServers": {
    "cforge-kit": {
      "command": "npx",
      "args": ["cforge-kit"]
    }
  }
}
```

## Templates

### C Templates

| Template | Description |
|----------|-------------|
| `c-cli` | C command-line application |
| `c-library` | C library with CMake |
| `c-embedded` | C for embedded systems |
| `c-safe-buffer-demo` | Safe buffer handling |

### C++ Templates

| Template | Description |
|----------|-------------|
| `cpp-cli` | C++ command-line application |
| `cpp-library` | C++ library |
| `cpp-service-core` | C++ service/application |
| `cpp-game-core` | C++ game engine |
| `cpp-header-only` | Header-only library |
| `cpp-cmake-conan` | CMake + Conan |
| `cpp-cmake-vcpkg` | CMake + vcpkg |
| `cpp-modules-experimental` | C++20 modules |

## Safety Model

- **Path validation** — Prevents directory traversal attacks
- **Schema validation** — Zod schemas on all MCP inputs
- **No shell execution** — Safe Node.js APIs only
- **Build isolation** — CMake builds to `build/` directory
- **Template whitelist** — Only predefined templates allowed

## Supported Platforms

- Linux (Ubuntu 20.04+, Debian 11+)
- macOS 12+ (Intel and Apple Silicon)
- Windows 10+ (WSL recommended)
- Docker

## Documentation

- [Architecture Docs](docs/architecture/) — System design
- [Agent Usage](docs/agent-usage/) — Claude Code, Cursor, MCP setup
- [Install Guides](docs/install/) — OS-specific installation
- [Final Report](final_report/) — Comprehensive audit results

## Verification

```bash
npm run build   # TypeScript compiles
npm run lint    # 14 warnings (pre-existing)
npm run test    # 58/58 tests pass
```

## License

MIT — see [LICENSE](LICENSE)