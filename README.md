# CForge Kit

> MCP server and CLI for safe, efficient C/C++ project scaffolding with built-in static analysis and quality gates.

[![npm version](https://img.shields.io/npm/v/cforge-kit)](https://www.npmjs.com/package/cforge-kit)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Node.js >=18](https://img.shields.io/badge/node-%3E%3D18.0.0-brightgreen)](https://nodejs.org)

## Quick Start

### Installation

```bash
npm install -g cforge-kit
```

### CLI Usage

```bash
# Check toolchain availability
cfk doctor

# List available templates
cfk templates

# Initialize a new C project
cfk init my-project --template c-cli

# Initialize a new C++ library
cfk init my-library --template cpp-library

# Inspect an existing project
cfk inspect ./my-project --json

# Generate CMake configuration
cfk cmake ./my-project --standard c17

# Create static analysis plan
cfk analysis-plan ./my-project
```

### MCP Server Usage

Start the MCP server for use with AI coding assistants:

```bash
# As MCP server (stdio mode)
cfk mcp

# Or via npx
npx cforge-kit mcp
```

Configure in your AI assistant (Claude Code, Cursor, etc.):

```json
{
  "mcpServers": {
    "cforge-kit": {
      "command": "npx",
      "args": ["cforge-kit", "mcp"]
    }
  }
}
```

### Agent Usage

CForge Kit supports multiple AI agent integrations:

**Claude Code**
```bash
# Install Claude Code MCP server
npx @anthropic-ai/claude-code

# Configure in ~/.claude/settings.json
```

**Cursor**
```bash
# Use Cursor's built-in MCP configuration
# Add cforge-kit server to cursor settings
```

See [docs/agent-usage/](docs/agent-usage/) for detailed setup guides.

## CLI Commands

| Command | Description |
|---------|-------------|
| `cfk doctor` | Check toolchain availability (cmake, clang, etc.) |
| `cfk init` | Initialize a new C/C++ project from a template |
| `cfk inspect` | Inspect existing project structure and dependencies |
| `cfk recommend` | Recommend project stack based on requirements |
| `cfk scaffold` | Generate project scaffolding from templates |
| `cfk cmake` | Generate CMake configuration files |
| `cfk analysis-plan` | Create static analysis plan for a project |
| `cfk security-plan` | Create security review plan |
| `cfk explain-diagnostic` | Explain compiler/linter diagnostic messages |
| `cfk templates` | List all available project templates |
| `cfk rules` | Manage static analysis rule packs |

## Supported Templates

### C Templates

| Template | Description |
|----------|-------------|
| `c-cli` | C command-line application |
| `c-library` | C library with CMake build |
| `c-embedded` | Embedded C project (bare-metal) |
| `c-safe-buffer-demo` | Safe buffer handling examples |

### C++ Templates

| Template | Description |
|----------|-------------|
| `cpp-cli` | C++ command-line application |
| `cpp-library` | C++ library with CMake |
| `cpp-service-core` | C++ service/core application |
| `cpp-cmake-conan` | C++ with CMake + Conan dependencies |
| `cpp-cmake-vcpkg` | C++ with CMake + vcpkg |
| `cpp-game-core` | C++ game engine core |
| `cpp-header-only` | Header-only library template |
| `cpp-modules-experimental` | C++20 modules (experimental) |

## Safety Model

### Path Security

All file operations validate paths to prevent directory traversal:
- Canonicalizes paths before validation
- Checks against allowlist of permitted directories
- Prevents escape from project root

### Schema Validation

All MCP tool inputs use Zod schemas:
- Type-safe parameter validation
- Clear error messages for invalid inputs
- Automatic schema documentation

### Static Analysis Integration

Templates include rules for:
- **clang-tidy**: C++ linting and modernizations
- **cppcheck**: C/C++ static analysis
- **clang-format**: Code formatting standards
- **Secure coding**: CERT C/C++ compliance rules

### Sandboxed Execution

- Generated projects build in isolated `build/` directory
- No system-wide modifications during build
- CMake presets enforce out-of-source builds

## Examples

### Create a C Library

```bash
cfk init mylib --template c-library
cd mylib
mkdir build && cd build
cmake ..
make
```

### Create a C++ CLI with Static Analysis

```bash
cfk init mycli --template cpp-cli
cd mycli
cfk analysis-plan .
# Apply recommended rules
```

### Use MCP Tools from Claude Code

```
You: Use cfk_inspect_project to analyze ./my-cpp-project

Assistant: (MCP) cfk_inspect_project called, returns:
- Project type: cpp-library
- C++ standard: c++17
- Dependencies: none
- Build system: CMake
- Recommendations: [cpp-service-core template upgrade path]
```

### CI/CD Integration

```yaml
# .github/workflows/ci.yml
- name: CForge Kit
  run: |
    npx cforge-kit doctor
    npx cforge-kit inspect . --json > project-info.json
```

## Configuration

### Environment Variables

| Variable | Description | Default |
|----------|-------------|---------|
| `CFK_TEMPLATE_DIR` | Custom template directory | `./templates` |
| `CFK_RULES_DIR` | Custom rules directory | `./rules` |
| `CFK_BUILD_DIR` | Build output directory | `./build` |

### Project Configuration

Create `.cforgerc` in project root:

```json
{
  "template": "cpp-library",
  "standard": "c++20",
  "rules": ["clang-tidy", "secure-cpp"],
  "sanitizers": ["address", "undefined"]
}
```

## Documentation

- [Architecture Docs](docs/architecture/) - System design and decisions
- [Agent Usage](docs/agent-usage/) - AI agent integration guides
- [Install Guides](docs/install/) - OS-specific installation
- [Template Docs](docs/architecture/04_TEMPLATE_SYSTEM.md) - Template system details
- [MCP Server](docs/architecture/06_MCP_SERVER_DESIGN.md) - MCP protocol implementation

## Status Badges

| Check | Status |
|-------|--------|
| TypeScript Build | ![Build](https://img.shields.io/badge/build-passing-brightgreen) |
| Tests | ![Tests](https://img.shields.io/badge/tests-passing-brightgreen) |
| Lint | ![Lint](https://img.shields.io/badge/lint-passing-brightgreen) |
| npm Package | ![npm](https://img.shields.io/badge/npm-v0.1.0-blue) |
| CI/CD | ![CI](https://github.com/cforge-kit/cforge-kit/workflows/CI/badge.svg) |

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for development guidelines.

## Security

See [SECURITY.md](SECURITY.md) for vulnerability reporting.

## License

MIT License - see [LICENSE](LICENSE)

## CHANGELOG

See [CHANGELOG.md](CHANGELOG.md) for version history.