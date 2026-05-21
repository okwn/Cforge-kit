# Security Policy

## Reporting Security Vulnerabilities

If you discover a security vulnerability within CForge Kit, please report it responsibly:

1. **Do NOT** create a public GitHub issue for security vulnerabilities
2. Email the maintainers directly with details
3. Allow time for assessment and patch development
4. We will acknowledge receipt within 48 hours
5. We will provide a timeline for remediation

## Supported Versions

| Version | Supported          |
| ------- | ------------------ |
| 0.1.x   | :white_check_mark: |

## Known Security Considerations

### Template Generation

- All generated code is scanned for path traversal vulnerabilities
- Template paths are validated against a whitelist of allowed directories
- No arbitrary shell execution is permitted in scaffold generation

### MCP Server

- All MCP tool inputs are validated using Zod schemas
- The server runs in stdio mode with no network exposure by default
- No external network calls are made by the MCP server itself

### Dependency Management

- Templates use dependency management tools (Conan, vcpkg) that handle their own security
- When using package managers, always verify package integrity
- Use version-pinned dependencies where possible

### Static Analysis

- Static analysis tools (clang-tidy, cppcheck) run on generated code
- These tools may have their own vulnerabilities; keep them updated
- Review tool output before applying changes automatically

## Secure Usage Guidelines

1. **Keep tools updated**: Regularly update clang, cmake, and static analysis tools
2. **Review generated code**: Always review scaffold output before building
3. **Validate external inputs**: If your templates accept user input, validate it
4. **Use version control**: Track changes to generated code
5. **Audit dependencies**: Review dependencies added via Conan/vcpkg

## Security-Related Configuration

### Compiler Sanitizers

Templates include sanitizer configurations for detecting:
- AddressSanitizer (ASAN) - memory errors
- MemorySanitizer (MSAN) - uninitialized memory
- ThreadSanitizer (TSAN) - concurrency errors
- UndefinedBehaviorSanitizer (UBSAN) - undefined behavior

Enable in CMake with `-DCFORGE_SANITIZERS=ON`

### Secure Coding Rules

The `secure-c` and `secure-cpp` rule packs enforce:
- CERT C/C++ coding standards
- MISRA C/C++ compliance where applicable
- Safe memory handling practices
- Input validation requirements

## Incident Response

If a security incident occurs:

1. Assess scope and impact
2. Contain the issue
3. Notify affected users
4. Develop and release a fix
5. Document lessons learned