# Roadmap

This document outlines the planned development direction for CForge Kit.

## Version 0.2.0 - Enhanced CLI

### Planned Features
- [ ] Interactive mode with guided project creation
- [ ] Template customization with prompts
- [ ] Better error messages with recovery suggestions
- [ ] Configuration file support (~/.cforgerc)

### CLI Improvements
- [ ] `cfk init --interactive` for guided setup
- [ ] `cfk update` to check for template updates
- [ ] `cfk config` to manage default settings
- [ ] Better shell completion (bash, zsh, fish)

## Version 0.3.0 - Template Expansion

### New Templates
- [ ] `c-arduino` - Arduino projects
- [ ] `cpp-raspberry-pi` - Raspberry Pi C++ projects
- [ ] `cpp-wxwidgets` - wxWidgets GUI applications
- [ ] `cpp-qt` - Qt application framework
- [ ] `c-freertos` - FreeRTOS embedded projects

### Template Features
- [ ] Template versioning with migration paths
- [ ] Template inheritance (base template + customizations)
- [ ] Community template registry

## Version 0.4.0 - Static Analysis Integration

### Analysis Improvements
- [ ] Automatic clang-tidy integration in CMake
- [ ] cppcheck integration with CMake
- [ ] Coverity scan integration
- [ ] SonarQube support

### IDE Integration
- [ ] VS Code extension
- [ ] CLion plugin
- [ ] Bear (compile_commands.json) support

## Version 0.5.0 - Build System Support

### Additional Build Systems
- [ ] Meson support
- [ ] Bazel support
- [ ] Buck support
- [ ] Buckle (experimental)

### Package Manager Integration
- [ ] Conan 2.0 support
- [ ] vcpkg improvements
- [ ] Hunter integration
- [ ] Spack support

## Version 1.0.0 - Production Release

### Requirements for 1.0
- [ ] Complete test coverage on core functionality
- [ ] 12+ templates all smoke-tested
- [ ] All rule packs documented and tested
- [ ] Security audit completed
- [ ] Performance benchmarks
- [ ] Documentation complete
- [ ] Community feedback incorporated

## Future Considerations

### Long-term Ideas (Post 1.0)
- Web-based project generator UI
- Template marketplace
- CI/CD pipeline generator
- Cloud build integration
- Dependency browser tool
- Cross-platform CI configurations

### Community Requests
- Windows ARM64 support
- WebAssembly template
- Rust interop templates
- Python bindings generator for C libraries

## Deprecation Policy

When deprecating features:
1. Announce in CHANGELOG.md at least 1 release early
2. Mark in code with deprecation warnings
3. Provide migration path documentation
4. Remove in the next minor version after 2 releases of warnings

## Version Support Policy

- Current release: Full support
- Previous minor version: Security fixes only
- Older versions: Community-supported