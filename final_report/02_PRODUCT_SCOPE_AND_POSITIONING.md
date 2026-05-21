# Product Scope and Positioning

## Product Definition

**CForge Kit (CFK)** is a developer tooling kit for C/C++ project scaffolding and quality assurance.

### Core Value Proposition

> "Safe, efficient C/C++ project scaffolding with built-in static analysis and quality gates"

### Target Users

1. **C/C++ developers** starting new projects who want production-ready scaffolding
2. **AI coding assistants** (Claude Code, Cursor, etc.) needing C/C++ development tools
3. **DevOps/CI engineers** needing consistent C/C++ project templates
4. **Embedded developers** needing bare-metal project templates

### What CFK Is NOT

- Not a package manager (uses Conan/vcpkg/pkg-config externally)
- Not a build system (uses CMake as the build generator)
- Not an IDE (provides tooling for IDEs, not the IDE itself)
- Not a compiler toolchain (requires gcc/clang/MSVC to be installed)

## Feature Scope

### In Scope (MVP)

| Feature | Description |
|---------|-------------|
| MCP Server | stdio-based server with 9 tools, 6 prompts |
| CLI | 11 subcommands for project management |
| Templates | 12 project templates (C: 4, C++: 8) |
| Rule Packs | 8 static analysis configurations |
| Path Security | Directory traversal prevention |
| Schema Validation | Zod validation on all MCP inputs |

### Out of Scope (Post-MVP)

- Interactive project wizard (v0.2)
- Template customization prompts (v0.2)
- VS Code / CLion plugins (v0.4)
- Meson / Bazel support (v0.5)
- Web-based project generator (post-1.0)

## Supported Environments

### Operating Systems
- Linux (Ubuntu 20.04+, Debian 11+)
- macOS 12+ (Intel and Apple Silicon)
- Windows 10+ (WSL recommended)

### Node.js
- Minimum: 18.0.0
- Recommended: 20.x LTS

### Toolchain Requirements (for building generated projects)
- CMake >= 3.16
- C compiler (gcc or clang)
- C++ compiler (g++ or clang++)
- ninja (optional, for faster builds)
- clang-format (optional)
- clang-tidy (optional)
- cppcheck (optional)

## Market Positioning

### Competing Tools

| Tool | Strengths | Weaknesses |
|------|-----------|------------|
| CMake Project Template | Standard CMake | No MCP/AI integration |
| pitchfork | Modern C++ only | Limited templates |
| build2 | Package management | Complex setup |
| Bazel | Scalable builds | Heavy, complex |
| **CForge Kit** | MCP/AI tooling, safety | New, small community |

### Differentiation

1. **MCP-first**: Only tool with native MCP server for AI integration
2. **Safety-focused**: Path validation, schema validation, secure coding rules
3. **Template variety**: 12 templates covering C, C++, embedded, games
4. **Decision engine**: Automated stack recommendations

## Version 0.1.0 MVP Scope Boundaries

### What Users Can Do

- Initialize C/C++ projects from templates
- Inspect existing projects for health and tooling
- Get stack recommendations for new projects
- Generate CMake configurations
- Plan static analysis and security reviews
- Explain compiler diagnostics
- List and manage rule packs

### What Users Cannot Do (Post-MVP)

- Customize templates interactively
- Generate CI/CD pipelines automatically
- Manage dependencies within CFK
- Build projects directly (delegates to CMake)
- Debug or run projects

## Success Metrics (Post-MVP)

1. npm downloads per month
2. GitHub stars
3. Number of templates
4. Issue resolution time
5. Community contributions