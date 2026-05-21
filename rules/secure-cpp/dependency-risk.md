# Third-Party Dependency Risk Management

Rules and patterns for managing risk from external dependencies.

## Core Principle

**Every dependency is a potential attack surface and maintenance burden. Dependencies must be evaluated for security, maintenance, and compatibility risks.**

## Risk Categories

### Security Risk
- Known vulnerabilities (CVEs)
- Supply chain attacks
- Malicious code

### Maintenance Risk
- Abandoned projects
- Infrequent updates
- Poor documentation

### Compatibility Risk
- API breaking changes
- ABI incompatibilities
- Compiler version requirements

## Good Patterns

### 1. Dependency Inventory

```json
// dependencies.json
{
  "dependencies": [
    {
      "name": "nlohmann/json",
      "version": "3.10.5",
      "license": "MIT",
      "last_updated": "2024-01-15",
      "vulnerabilities": [],
      " Alternatives": ["rapidjson", "simdjson"],
      "rationale": "Header-only, widely used, well-maintained"
    }
  ]
}
```

### 2. Minimal Dependency

```cpp
// GOOD: Only include what's needed
#include <vector>      // Standard library - no risk
#include <memory>      // Standard library
#include <string_view> // C++17

// BAD: Heavy external dependency for simple task
#include <boost/filesystem.hpp>  // Heavy dependency

// GOOD: Use standard library when possible
#include <filesystem>  // C++17 standard
```

### 3. Vendor Dependencies

```cmake
# GOOD: Vendored dependencies
set(VENDORED_LIBS_DIR "${CMAKE_SOURCE_DIR}/vendor")
add_subdirectory(${VENDORED_LIBS_DIR}/mylib)

# Or use FetchContent
include(FetchContent)
FetchContent_Declare(
    mylib
    GIT_REPOSITORY https://github.com/example/mylib.git
    GIT_TAG v1.2.3
)
FetchContent_MakeAvailable(mylib)
```

### 4. Version Pinning

```cmake
# Pin exact versions
find_package(mylib 1.2.3 EXACT)
# Or in conanfile.txt
[requires]
mylib/1.2.3

# Or in vcpkg
vcpkg install mylib:x64-linux@1.2.3
```

### 5. Security Vulnerability Scanning

```bash
# Use package-check or similar
# GitHub Advisory Database
npm audit          # For npm dependencies
pip-audit          # For Python
cargo-audit        # For Rust
```

## Bad Patterns

### 1. Unpinned Dependencies

```cmake
# BAD: Any version accepted
find_package(mylib)  # Could use any version!

# GOOD: Specific version required
find_package(mylib 1.2.3 REQUIRED)
```

### 2. Automatic Updates

```bash
# BAD: Always use latest
vcpkg install mylib  # Gets latest, unpredictable!

# GOOD: Pin to known-good version
vcpkg install mylib:x64-linux@1.2.3
```

### 3. Trust Without Verification

```cpp
// BAD: Copy-pasted code from internet without review
#include "https://raw.githubusercontent.com/user/repo/master/utility.h"
```

### 4. Over-linking

```cmake
# BAD: Link everything transitively
target_link_libraries(myapp PRIVATE external_dependency)
# Now we depend on all of external_dependency's dependencies!
```

## Dependency Evaluation Checklist

| Criterion | Questions |
|-----------|-----------|
| **Need** | Is this truly necessary? Can we implement it ourselves? |
| **Security** | Any known CVEs? Is it actively maintained? |
| **License** | Compatible with our license? |
| **Size** | What's the binary size impact? |
| **Maintainers** | Is it actively maintained? |
| **Alternatives** | Are there better options? |

## License Compatibility Matrix

| License | Permissive Use | Copyleft Use |
|---------|---------------|--------------|
| MIT | Yes | No |
| BSD | Yes | No |
| Apache 2.0 | Yes | No |
| LGPL | Yes | Only if modified |
| GPL | Yes | Requires GPL |
| MPL | Yes | Requires MPL |

## Supply Chain Security

### 1. Verify Integrity

```bash
# Use checksums/SIG to verify downloads
sha256sum -c mylib-1.2.3.tar.gz.sha256
gpg --verify mylib-1.2.3.tar.gz.sig
```

### 2. Minimal Permissions

```json
// .github/workflows/dependencies.yml
permissions:
  contents: read  # Only read access
```

### 3. Pin to Commit Hash

```yaml
# GitHub Actions
- uses: actions/checkout@v4
  with:
    ref: abc123def456...  # Pin to specific commit
```

## Build Reproducibility

```cmake
# Ensure consistent builds
set(CMAKE_POLICY_VERSION_MINIMUM 3.10)
set(CMAKE_POLICY_VERSION_MAXIMUM 3.21)
```

## Static Analysis

### License Checkers

```bash
# scancode-toolkit
scancode --license --quiet --output-file=licenses.json vendor/

# Fossology
fossology -c fossology.conf scan path/to/dependency
```

### Security Scanning

```bash
# OWASP Dependency-Check
dependency-check --project "MyProject" --scan vendor/

# Or in CI
- name: Run security audit
  run: |
    pip install safety
    safety check --json --output=results.json
```

## Audit Checklist

- [ ] All dependencies documented
- [ ] Versions pinned
- [ ] No CVEs in dependencies
- [ ] License compatible with project
- [ ] Minimal dependencies (no over-linking)
- [ ] Vendor or use package manager consistently
- [ ] Regular updates scheduled
- [ ] Supply chain security measures in place