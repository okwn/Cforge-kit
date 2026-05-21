# CForge Kit CLI Installation

The `cfk` CLI provides a user-facing interface to CForge Kit for agents and humans without requiring MCP client setup.

## Installation

### From npm (recommended)

```bash
npm install -g cforge-kit-mcp
```

This installs the `cfk` command globally.

### From source

```bash
git clone https://github.com/your-org/cforge-kit.git
cd cforge-kit
npm install
npm run build
npm link
```

The `npm link` command makes `cfk` available globally.

## Quick Start

```bash
# Check environment
cfk doctor

# List available templates
cfk templates

# Recommend a stack for your project
cfk recommend --language cpp --project-type library --platforms linux,windows,macos

# Inspect current project
cfk inspect

# Generate CMake configuration
cfk cmake --project-name mylib --language cpp
```

## Global Options

| Option | Description |
|--------|-------------|
| `--json` | Output results as JSON |
| `--version` | Show CLI version |
| `--help` | Show help for any command |

## Exit Codes

| Code | Meaning |
|------|---------|
| 0 | Success |
| 1 | Usage error |
| 2 | Not found |
| 3 | Execution error |
| 4 | Validation error |

## Configuration

CForge Kit looks for `cforge.config.json` in the current directory. Create one with `cfk init --write`.

## Path Safety

The CLI prevents path traversal attacks. All paths are validated against the current working directory. Arbitrary path access is not allowed.

## No Network by Default

The CLI does not make network requests by default. Templates and rules are loaded from the local installation.