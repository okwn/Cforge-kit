# Release and Distribution

## Distribution Model

CForge Kit is distributed as an npm package with two entry points:
- CLI tool: `cfk` command
- MCP server: stdio-based Model Context Protocol server

## Package Structure

```
cforge-kit/
├── dist/              # Compiled TypeScript
├── templates/         # Project templates
├── rules/             # Static analysis rules
├── docs/              # Documentation
├── README.md          # Quick start guide
├── CHANGELOG.md       # Version history
└── LICENSE            # MIT license
```

## npm Package

### Publishing

```bash
# Dry run to verify
npm pack --dry-run

# Publish
npm publish --access public
```

### Scoped Package

Package is published as `cforge-kit` (no scope).

### Versioning

Semantic versioning (semver):
- MAJOR: Breaking changes
- MINOR: New features (backward compatible)
- PATCH: Bug fixes

### Pre-release Versions

Alpha/beta releases use prerelease tags:
- `0.2.0-alpha.1`
- `0.2.0-beta.2`

## Installation

### npm (Recommended)

```bash
npm install -g cforge-kit
```

### Manual Installation

```bash
# Download release from GitHub
tar -xzf cforge-kit-*.tgz
cd package
npm install
npm run build
```

## GitHub Releases

Releases are created from git tags:

```bash
# Create tag
git tag v0.1.0 -m "Release v0.1.0"

# Push tag
git push origin v0.1.0
```

This triggers the release workflow which:
1. Runs full test suite
2. Builds the package
3. Publishes to npm
4. Creates GitHub release with CHANGELOG

## CI/CD Pipeline

### Workflows

1. **ci.yml** - Runs on every push/PR
   - Type check
   - Lint
   - Tests
   - CLI smoke tests

2. **template-smoke-tests.yml** - Template validation
   - Configures and builds each key template
   - Skips gracefully if compilers unavailable

3. **release.yml** - Runs on version tags
   - Full validation
   - npm publish
   - GitHub release creation

### Release Triggers

| Event | Workflow |
|-------|----------|
| Push to main | ci.yml |
| PR to main | ci.yml |
| Push tag v* | release.yml |
| Manual dispatch | release.yml (dry-run) |

## Distribution Targets

### Primary: npm Registry

npm is the primary distribution channel:
- Global install: `npm install -g cforge-kit`
- Local install: `npm install cforge-kit`

### Secondary: GitHub Releases

GitHub releases provide:
- Archive downloads (.tgz)
- Release notes
- Historical access to old versions

### Future: Homebrew

Potential homebrew formula for macOS/Linux:
```bash
brew install cforge-kit
```

## Compatibility

### Node.js

Minimum: Node.js 18.0.0

### Operating Systems

- Linux (Ubuntu 20.04+, Debian 11+)
- macOS 12+ (Intel and Apple Silicon)
- Windows 10+ (via WSL recommended)

### Toolchain Requirements

For full functionality:
- CMake >= 3.16
- C compiler (gcc, clang)
- C++ compiler (g++, clang++)
- clang-format (optional, for formatting)
- clang-tidy (optional, for linting)
- cppcheck (optional, for static analysis)

## Updating

```bash
# Update to latest
npm update -g cforge-kit

# Check version
cfk --version
```

## Uninstalling

```bash
npm uninstall -g cforge-kit
```

## Verification

Verify installed version:
```bash
cfk doctor
```

Verify npm package integrity:
```bash
npm pack --dry-run
```