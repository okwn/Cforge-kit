# Secure C++ Coding Rule Packs

Security-focused rules and patterns for C++ programming.

## Files

| File | Topic |
|------|-------|
| `lifetime.md` | Object lifetime and memory safety |
| `exceptions.md` | Exception safety |
| `concurrency.md` | Thread safety |
| `abi-boundaries.md` | Stable ABI practices |
| `dependency-risk.md` | Third-party risk management |

## Core Principle

> Modern C++ provides memory safety tools (smart pointers, RAII) but they're only effective when used consistently and correctly.

## MVP Default Profile

Use `cpp-modern.yml` (clang-tidy) and enable sanitizers in debug:
- ASan for memory access violations
- UBSan for undefined behavior
- Smart pointers required (no raw new/delete)

## Production Strict Profile

Full security posture:
- All MVP checks
- `cpp-strict.yml` clang-tidy configuration
- Manual review for concurrency, ABI, dependencies
- Security-focused static analysis

## Agent Instructions

### When to Apply
- **All new code**: Security patterns from the start
- **Code review**: Security rules on all PRs
- **Legacy modernization**: Prioritize critical paths
- **Security audits**: Full review with all rules

### How Strict to Be
- **Dev**: Automated checks (clang-tidy, sanitizers)
- **CI gating**: Fail on security-relevant warnings
- **Security audit**: Manual review + automated checks

### What NOT to Auto-Fix
1. **ABI changes**: Can't auto-fix without review
2. **Smart pointer conversions**: May change semantics
3. **Concurrency patterns**: Always require human review
4. **Exception specifications**: Always require human review

### When to Ask for Human Review
1. **Smart pointer ownership**: Complex ownership patterns
2. **Thread safety**: Synchronization primitives
3. **ABI compatibility**: Library API changes
4. **Dependency changes**: Third-party library updates

## Common Vulnerabilities

| Vulnerability | Prevention |
|---------------|------------|
| Use-after-free | Smart pointers, lifetime awareness |
| Double-free | Smart pointers (automatic cleanup) |
| Memory leak | RAII, smart pointers |
| Data race | Mutexes, atomics, lock-free |
| Deadlock | Consistent lock ordering |
| Exception safety | noexcept, strong guarantee |
| Type confusion | std::variant, proper casting |

## Integration

```bash
# Security-focused clang-tidy
clang-tidy -checks='cppcoreguidelines-*,modernize-*,performance-*,bugprone-*,misc-*' src/*.cpp

# Enable security sanitizers
cmake -DCMAKE_BUILD_TYPE=Debug -DENABLE_ASAN=ON -DENABLE_UBSAN=ON
```