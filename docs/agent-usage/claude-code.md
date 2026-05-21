# CForge Kit for Claude Code

This guide shows how to use CForge Kit from Claude Code via the CLI.

## Installation in Claude Code

Install globally via npm:

```bash
npm install -g cforge-kit-mcp
```

Then use the CLI directly in your prompts:

```
Use cfk to inspect the current project and recommend a build stack.
```

## Available Commands

### cfk doctor

Check if your system has the required C/C++ build tools:

```bash
cfk doctor
```

Output:
```
=== CForge Kit Environment Check ===

  ✓ node v24.15.0
  ✓ cmake v3.28.0
  ✓ ninja v1.13.0
  ✓ gcc v14.2.0
  ✓ clang v18.1.0
  ✓ clang-tidy v18.1.0
  ✓ cppcheck v2.12.0

7/7 tools available
```

### cfk inspect

Analyze the current project structure:

```bash
cfk inspect
```

Output:
```
=== Project Inspection ===

Path: /home/user/my-cpp-project
Language: cpp
Health Score: 85/100
Build System: CMake

Files:
  C: 0, C++: 45, Headers: 82

Tooling:
  clang-format: yes
  clang-tidy: yes
  CI: detected
  Tests: tests/, test/

Recommendations:
  • Add CMakeLists.txt for build configuration
```

### cfk recommend

Get recommended toolchain for your project:

```bash
cfk recommend --language cpp --project-type library --platforms linux,macos,windows
```

Output:
```
=== Stack Recommendation ===

Language: cpp
Project Type: library
Platforms: linux, macos, windows

Build System: CMake 3.21+
Dependency Manager: vcpkg
Testing: Catch2
Static Analysis: clang-tidy, cppcheck

Compiler Warnings (MVP): -Wall -Wextra -Wpedantic -Werror
Compiler Warnings (Production): -Wall -Wextra -Wpedantic -Wconversion -Werror
```

### cfk scaffold

Create a new project from a template:

```bash
cfk scaffold --template cpp-library --target ./myproject --write
```

Dry-run by default (no files written). Use `--write` to actually create files.

### cfk templates

List all available project templates:

```bash
cfk templates
```

### cfk cmake

Generate CMakeLists.txt and CMakePresets.json suggestions:

```bash
cfk cmake --project-name mylib --language cpp
```

### cfk analysis-plan

Generate a static analysis plan for your project:

```bash
cfk analysis-plan --path ./src --tools clang-tidy,cppcheck
```

### cfk security-plan

Get a security review checklist:

```bash
cfk security-plan --language cpp
```

### cfk explain-diagnostic

Explain a compiler error:

```bash
cfk explain-diagnostic --diagnostic "segmentation fault" --compiler gcc --language c
```

### cfk rules

List available rule packs:

```bash
cfk rules
```

## Claude Code Integration Examples

### "Check if my environment is ready for C++ development"

```bash
cfk doctor --json
```

### "Analyze this project and tell me what's missing"

```bash
cfk inspect --json
```

### "Recommend a build stack for a C library targeting Linux and Windows"

```bash
cfk recommend --language c --project-type library --platforms linux,windows --json
```

### "Create a new C++ CLI project in ./myapp"

```bash
cfk scaffold --template cpp-cli --target ./myapp --write
```

### "What static analysis should I run on this project?"

```bash
cfk analysis-plan --json
```

## Using MCP Together with CLI

CForge Kit can be used both via MCP (for knowledge and prompts) and via CLI (for tooling commands). They complement each other:

| Capability | MCP | CLI |
|------------|-----|-----|
| Project inspection | ✓ | ✓ |
| Stack recommendations | ✓ | ✓ |
| Scaffold generation | ✓ | ✓ |
| Tool execution | | ✓ |
| Error explanation | ✓ | ✓ |
| Rule packs | ✓ | ✓ |
| Templates listing | ✓ | ✓ |

## JSON Output for Scripting

Use `--json` flag for machine-readable output:

```bash
cfk recommend --language cpp --project-type library --platforms linux --json | jq '.recommendation.buildSystem'
```

## Notes

- All write operations are dry-run by default
- Use `--write` flag to actually create files
- Path traversal is blocked for security
- Exit codes indicate success/failure type