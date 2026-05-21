# Security Model

## Overview

CForge Kit handles C/C++ project scaffolding and provides static analysis tools. Security considerations span the MCP server, CLI, template generation, and static analysis integration.

## Threat Model

### Trusted Components
- CForge Kit codebase (this repository)
- User's local machine where CLI runs
- Development toolchain (cmake, clang, etc.)

### Untrusted Inputs
- User-provided project paths (must validate for traversal)
- User-provided template customization options
- External dependency packages (Conan, vcpkg)
- Third-party static analysis tool output

### Boundaries
- MCP server runs in stdio mode (no network)
- CLI operates on local filesystem only
- Templates generate code, not execute it
- Static analysis is read-only

## Input Validation

### Path Validation

All user-provided paths are validated to prevent directory traversal:

```typescript
// Allowed: /home/user/myproject
// Blocked: /etc/passwd, ../../../root, /tmp/../root

function validatePath(path: string): boolean {
  const resolved = path.resolve(path);
  // Must be under allowed base directories
  // Must not contain traversal patterns
  // Must not be absolute path outside allowed roots
}
```

### Schema Validation

All MCP tool inputs use Zod schemas:

```typescript
const ToolInputSchema = z.object({
  projectPath: PathSchema,
  templateName: z.enum(ALLOWED_TEMPLATES),
  options: z.record(z.unknown()).optional(),
});
```

### Template Name Validation

Template names are validated against a whitelist:
- c-cli, c-library, c-embedded, c-safe-buffer-demo
- cpp-cli, cpp-library, cpp-service-core
- cpp-cmake-conan, cpp-cmake-vcpkg
- cpp-game-core, cpp-header-only, cpp-modules-experimental

No arbitrary template names are accepted.

## Template Generation Security

### Safe Code Generation

Templates generate C/C++ code that follows secure coding practices:
- No hardcoded credentials
- Safe memory handling in C templates
- Input validation in generated code
- Proper error handling patterns

### Build System Isolation

Generated projects:
- Cannot modify files outside their project directory
- Cannot execute arbitrary shell commands
- Build outputs go to designated build/ directory
- No install targets that write to system paths

## Static Analysis

### Tool Security

Static analysis tools (clang-tidy, cppcheck) are:
- Read-only operations on source code
- Configured via project-local rule packs
- Cannot modify source files unless explicitly requested
- Output-only operations

### Rule Pack Integrity

Rule packs in `rules/` are:
- Project-local configurations
- Not executed, only referenced by tools
- Reviewable before application

## Dependency Management

### External Packages

When templates use Conan or vcpkg:
- Dependencies are declared in manifest files
- No automatic execution of remote code
- Package integrity depends on the package manager
- Users should review package sources

### Build Reproducibility

- CMake presets lock dependency versions where possible
- SHA256 hashes for pinned dependencies
- Documentation of required toolchain versions

## Operational Security

### No Network Access

The MCP server:
- Uses stdio communication only
- Makes no outbound network connections
- Cannot be exploited for remote attacks

### CLI Security

The CLI:
- Operates only on explicitly provided paths
- Validates all path inputs
- Logs operations without sensitive data
- Does not store credentials

## Security Updates

When a security vulnerability is discovered:
1. Assess scope and impact
2. Develop fix in private
3. Notify users via security advisory
4. Release patch version
5. Document vulnerability in CHANGELOG

## Reporting Security Issues

See [SECURITY.md](../SECURITY.md) for reporting procedures.

## Security Best Practices for Users

1. Review generated code before building
2. Keep toolchain and static analysis tools updated
3. Use version control on generated projects
4. Pin dependency versions in production
5. Run static analysis in CI/CD pipelines
6. Enable compiler warnings and treat them as errors