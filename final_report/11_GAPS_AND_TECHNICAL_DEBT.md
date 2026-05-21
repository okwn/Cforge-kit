# Gaps and Technical Debt

## Identified Gaps

### MVP Gaps (Should Address Before 1.0)

| Gap | Severity | Impact | Fix |
|-----|----------|--------|-----|
| Git repository not initialized | HIGH | CI cannot run | Initialize git |
| GitHub repo not created | HIGH | CI cannot activate | Create GitHub repo |
| MCP `cfk mcp` subcommand missing | MEDIUM | Inconvenient MCP start | Add CLI subcommand |
| Init command implementation incomplete | MEDIUM | `cfk init` may not work | Verify and fix |

### Post-MVP Gaps (Future Versions)

| Gap | Target Version | Priority |
|-----|----------------|----------|
| Interactive project wizard | v0.2 | HIGH |
| Template customization | v0.2 | HIGH |
| Shell completion | v0.2 | MEDIUM |
| VS Code extension | v0.4 | HIGH |
| CLion plugin | v0.4 | MEDIUM |
| Meson support | v0.5 | MEDIUM |
| Bazel support | v0.5 | LOW |
| Web-based project generator | post-1.0 | LOW |

## Technical Debt

### High Priority Debt

#### 1. Unused Import Warnings
**Files:** 14 files with unused imports
**Impact:** 14 lint warnings
**Effort:** < 1 hour to fix
**Status:** Post-MVP cleanup

#### 2. Test Coverage Gaps
**Missing Coverage:**
- No integration tests (CLI end-to-end)
- No template build tests (only smoke tests in CI)
- No MCP server integration tests
**Effort:** 1-2 weeks for adequate coverage
**Status:** Post-MVP

#### 3. Decision Engine Edge Cases
**Issues:**
- C++ embedded uses `cpp-cli` template (no dedicated template)
- C++26 always falls back to C++23 (no early exit)
- Explicit `standardPreference` can be overridden by `performanceCritical`
**Effort:** < 1 day to fix
**Status:** Post-MVP

### Medium Priority Debt

#### 4. Error Handling Inconsistency
**Issue:** No centralized error handler
**Impact:** Inconsistent error messages
**Effort:** 1-2 days to implement
**Status:** Post-MVP

#### 5. Logging Strategy
**Issue:** No structured logging
**Impact:** Hard to debug in production
**Effort:** 1 day
**Status:** Post-MVP

#### 6. Configuration Schema
**Issue:** No formal `.cforgerc` schema
**Impact:** README mentions config file but no spec
**Effort:** 2 days
**Status:** Post-MVP

### Low Priority Debt

#### 7. Documentation Gaps
| Document | Missing |
|----------|---------|
| Architecture 01-02 | Numbered docs don't exist |
| Error handling ADR | No ADR |
| Logging ADR | No ADR |
| Configuration ADR | No ADR |

#### 8. cpp-modules-experimental
**Issue:** MODULE library type can't be linked
**Status:** Marked experimental, documented as limitation

## Template Gaps

### Missing Templates (Roadmap)

| Template | Priority | Notes |
|----------|----------|-------|
| c-arduino | v0.3 | Arduino projects |
| cpp-raspberry-pi | v0.3 | RPi C++ projects |
| cpp-qt | v0.3 | Qt application |
| cpp-wxwidgets | v0.3 | wxWidgets GUI |
| c-freertos | v0.3 | FreeRTOS projects |

### Template Versioning
**Issue:** No template versioning system
**Impact:** Cannot migrate templates
**Status:** Post-MVP

## CI/CD Gaps

### Not Implemented
| Feature | Status | Notes |
|---------|--------|-------|
| Parallel template tests | NOT PARALLEL | Sequential jobs |
| Coverage enforcement | NO GATE | Coverage collected but not enforced |
| Cache optimization | PARTIAL | npm cache only |

## Security Debt

| Issue | Severity | Status |
|-------|----------|--------|
| No audit logging | MEDIUM | Post-MVP |
| No rate limiting | LOW | Only local use |
| No request ID tracing | LOW | Post-MVP |

## Known Limitations

### c-embedded Template
- Requires cross-compiler for ARM/embedded
- Cannot build on host machine
- Marked in README

### cpp-modules-experimental
- MODULE library type issue
- Experimental status
- Not recommended for production

### cpp-cmake-conan/vcpkg
- Require pre-configured package manager
- Not buildable out-of-box
- Documented in templates

## Performance Debt

| Issue | Impact | Status |
|-------|--------|--------|
| No caching in MCP server | Latency on repeated calls | Post-MVP |
| Template copy is synchronous | UI blocking | Post-MVP |
| No incremental inspection | Full project scan | Post-MVP |

## Recommended Cleanup Order

1. **Before MVP release:**
   - Initialize git repository
   - Create GitHub repository
   - Add `cfk mcp` CLI subcommand
   - Verify `cfk init` implementation

2. **v0.2:**
   - Fix unused imports
   - Add interactive wizard
   - Add shell completion
   - Add MCP health check tool

3. **v0.3:**
   - Add missing templates
   - Add template versioning
   - Fix decision engine edge cases

4. **v0.4:**
   - Add VS Code extension
   - Add error handling ADR
   - Add logging strategy
   - Add integration tests

5. **v0.5:**
   - Add Meson/Bazel support
   - Add coverage enforcement
   - Add audit logging

## Debt Impact Assessment

| Debt Item | Frequency | Impact | Priority |
|-----------|-----------|--------|----------|
| Unused imports | Every build | Noise | LOW |
| No `cfk mcp` command | Every MCP use | Inconvenience | MEDIUM |
| Git not initialized | BLOCKING | CI can't run | CRITICAL |
| No integration tests | Per feature | Quality risk | MEDIUM |
| c-embedded can't build | Per use | Broken template | MEDIUM |

## Summary

**MVP Blocking Issues:** 1
- Git repository not initialized

**High Priority Issues:** 3
- GitHub repo not created
- MCP subcommand missing
- Init command needs verification

**Medium Priority Issues:** 5
- Decision engine edge cases
- Error handling inconsistency
- Logging strategy
- Test coverage gaps
- c-embedded broken on host

**Low Priority Issues:** 8+
- Unused imports
- Documentation gaps
- Performance optimizations

**Verdict:** MVP release is blocked by git initialization only. All other issues are non-blocking.