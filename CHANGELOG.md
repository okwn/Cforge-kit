# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/).

## [0.1.0] - 2026-05-22

### Added

- **MCP Server** (`cfk`): Full Model Context Protocol server with 9 tools, 6 prompts, and resource templates for C/C++ development
  - `cfk_inspect_project` - Inspect existing C/C++ projects
  - `cfk_recommend_stack` - Recommend project stack based on requirements
  - `cfk_generate_scaffold` - Generate project scaffolding from templates
  - `cfk_generate_cmake` - Generate CMake configuration
  - `cfk_static_analysis_plan` - Create static analysis plans
  - `cfk_security_review_plan` - Create security review plans
  - `cfk_explain_diagnostic` - Explain compiler/linter diagnostics
  - `cfk_portability_matrix` - Generate portability matrices
  - `cfk_dependency_plan` - Plan dependency management

- **CLI** (`cfk`): Commander-based CLI with 11 subcommands
  - `doctor` - Check toolchain availability
  - `init` - Initialize new C/C++ projects
  - `inspect` - Inspect existing projects
  - `recommend` - Recommend project stack
  - `scaffold` - Generate project scaffolding
  - `cmake` - Generate CMake files
  - `analysis-plan` - Create static analysis plans
  - `security-plan` - Create security review plans
  - `explain-diagnostic` - Explain diagnostics
  - `templates` - List available templates
  - `rules` - Manage rule packs

- **Templates**: 12 C/C++ project templates
  - `c-cli` - C command-line application
  - `c-library` - C library project
  - `c-embedded` - C embedded systems project
  - `c-safe-buffer-demo` - C safe buffer handling demo
  - `cpp-cli` - C++ command-line application
  - `cpp-library` - C++ library project
  - `cpp-service-core` - C++ service/core application
  - `cpp-cmake-conan` - C++ with CMake + Conan
  - `cpp-cmake-vcpkg` - C++ with CMake + vcpkg
  - `cpp-game-core` - C++ game engine core
  - `cpp-header-only` - C++ header-only library
  - `cpp-modules-experimental` - C++ modules (experimental)

- **Rule Packs**: Static analysis rule configurations
  - `clang-format` - Code formatting rules
  - `clang-tidy` - C++ linting rules
  - `compiler-warnings` - Compiler warning configurations
  - `cppcheck` - C++ static analysis
  - `include-what-you-use` - Include hygiene checks
  - `sanitizers` - Address/Memory/Thread sanitizers
  - `secure-c` - C security rules (CERT C compliant)
  - `secure-cpp` - C++ security rules

- **Documentation**
  - Architecture docs (SKILL_KNOWLEDGE_MODEL, TEMPLATE_SYSTEM, CMAKE_POLICY, MCP_SERVER_DESIGN, RULE_PACKS, DECISION_ENGINE)
  - Agent usage guides (Claude Code, Cursor, Generic CLI agents, MCP clients)
  - OS-specific install guides (Linux, macOS, Windows, WSL, Docker)

### Security

- Path security validation to prevent directory traversal
- Zod schema validation on all MCP inputs
- Safe buffer handling in C templates
- Security-focused rule packs (secure-c, secure-cpp)

### Infrastructure

- GitHub Actions CI/CD workflows
- Template smoke tests
- npm packaging with proper metadata