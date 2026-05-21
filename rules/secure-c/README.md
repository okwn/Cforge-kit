# Secure C Coding Rule Packs

Security-focused rules and patterns for C programming.

## Files

| File | Topic |
|------|-------|
| `buffer-safety.md` | Buffer overflow prevention |
| `integer-safety.md` | Integer overflow/underflow |
| `ownership-contracts.md` | Memory ownership patterns |
| `file-io.md` | Secure file operations |
| `network-io.md` | Secure network programming |

## Core Principle

> C provides no memory safety. Every buffer access, integer operation, and resource allocation must be explicitly validated.

## MVP Default Profile

Use `c-safe.yml` (clang-tidy) and enable sanitizers in debug:
- ASan for buffer access violations
- UBSan for undefined behavior
- Manual code review for ownership patterns

## Production Strict Profile

Full security posture:
- All MVP checks
- FORTIFY_SOURCE=2 in production builds
- Stack canaries enabled
- Position-independent executables
- Manual security review for critical paths

## Agent Instructions

### When to Apply
- **All new code**: Security patterns must be followed from the start
- **Code review**: Check security rules on all PRs
- **Legacy code**: Prioritize critical paths (authentication, file I/O, network)
- **Security audits**: Full review with all rules enabled

### How Strict to Be
- **Dev**: Automated checks (clang-tidy, sanitizers) are sufficient
- **CI gating**: Fail on any security-relevant clang-tidy warnings
- **Security audit**: Manual review + automated checks

### What NOT to Auto-Fix
1. **Manual memory ownership**: Can't auto-fix ownership patterns
2. **Cryptographic operations**: Always require human review
3. **Authentication code**: Always require human review
4. **Protocol implementations**: Always require human review

### When to Ask for Human Review
1. **Buffer access patterns**: Complex bounds checking logic
2. **Integer arithmetic in security context**: Overflow can be intentional in some contexts
3. **File path handling**: Path traversal issues
4. **Network protocol parsing**: Stateful protocol vulnerabilities

## Common Vulnerabilities

| Vulnerability | Prevention |
|---------------|------------|
| Buffer overflow | Bounds checking, safe string functions |
| Integer overflow | Range checking, checked arithmetic |
| Use-after-free | Clear pointers after free, ownership tracking |
| Double-free | Track allocation state |
| Null dereference | Validate all pointers before use |
| Path traversal | Validate and sanitize paths |
| Format string | Use constant format strings |

## Integration

```bash
# Enable security checks in build
CFLAGS="-fstack-protector-strong -D_FORTIFY_SOURCE=2 -O2"
LDFLAGS="-z relro -z now"

# Run clang-tidy security checks
clang-tidy -checks='cppcoreguidelines-*,bugprone-*,cert-*,misc-*,performance-*' src/*.c

# Enable ASan for testing
gcc -fsanitize=address -g -O1 program.c -o program
```