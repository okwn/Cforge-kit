# Final MVP Release Plan

## Pre-Release Checklist

### Must Complete Before Release

| Task | Status | Owner |
|------|--------|-------|
| Initialize git repository | TODO | Maintainer |
| Create GitHub repository | TODO | Maintainer |
| Push code to GitHub | TODO | Maintainer |
| Enable GitHub Actions | TODO | GitHub settings |
| Add NPM_TOKEN to GitHub secrets | TODO | Maintainer |
| Verify `cfk init` implementation | TODO | Post-audit |

### Verification Commands to Run

```bash
# 1. Final build verification
npm run build && npm run lint && npm run test

# 2. CLI smoke tests
node dist/cli/index.js doctor
node dist/cli/index.js templates
node dist/cli/index.js inspect . --json

# 3. Recommendation engine
node dist/cli/index.js recommend --language c --project-type cli --json
node dist/cli/index.js recommend --language cpp --project-type library --json

# 4. Package verification
npm pack --dry-run

# 5. Template smoke test
cd templates/c-cli && mkdir -p build && cd build && cmake .. && make
```

### GitHub Actions Verification

After first push:
1. Check Actions tab on GitHub
2. Verify CI workflow runs on main
3. Verify template smoke tests run
4. Check release workflow triggers on tag

## Release Process

### Step 1: Initialize Git

```bash
git init
git add .
git commit -m "feat: initial CForge Kit v0.1.0 MVP

- MCP server with 9 tools
- CLI with 11 subcommands
- 12 project templates
- 8 static analysis rule packs
- Full documentation
- GitHub Actions CI/CD"
```

### Step 2: Create GitHub Repository

1. Go to https://github.com/new
2. Create public or private repository named `cforge-kit`
3. Do NOT initialize with README (we have content)

### Step 3: Push to GitHub

```bash
git remote add origin https://github.com/cforge-kit/cforge-kit.git
git branch -M main
git push -u origin main
```

### Step 4: Create Release Tag

```bash
git tag v0.1.0
git push origin v0.1.0
```

This triggers `release.yml` which:
1. Runs full CI (build, lint, test)
2. Runs CLI smoke tests
3. Runs template smoke tests
4. Publishes to npm (if NPM_TOKEN set)
5. Creates GitHub release

### Step 5: Verify npm Package

```bash
# After release workflow completes
npm view cforge-kit
npm install -g cforge-kit
cfk --version
```

## Post-Release Tasks

### Immediate (Day of Release)

| Task | Status |
|------|--------|
| Verify GitHub Actions passed | TODO |
| Verify npm package published | TODO |
| Verify GitHub release created | TODO |
| Announce in relevant channels | TODO |

### Week After Release

| Task | Priority |
|------|----------|
| Monitor for bug reports | HIGH |
| Fix any critical issues | HIGH |
| Collect user feedback | MEDIUM |
| Update roadmap based on feedback | MEDIUM |

## Versioning Plan

| Version | Target | Scope |
|---------|--------|-------|
| 0.1.0 | MVP | Core functionality |
| 0.2.0 | Q3 2026 | Interactive wizard, shell completion |
| 0.3.0 | Q4 2026 | New templates (Arduino, Qt, etc.) |
| 0.4.0 | Q1 2027 | IDE plugins, CI/CD integration |
| 0.5.0 | Q2 2027 | Meson/Bazel support |
| 1.0.0 | Q3 2027 | Production release |

## Hotfix Process

For critical bugs in released versions:

```bash
# 1. Create hotfix branch
git checkout -b hotfix/v0.1.1 v0.1.0

# 2. Fix the bug
# ... make changes ...

# 3. Test
npm run build && npm run test

# 4. Commit and tag
git commit -m "fix: critical bug description"
git tag v0.1.1
git push origin hotfix/v0.1.1 v0.1.1
```

## Rollback Plan

If v0.1.0 causes critical issues:

1. **Do NOT delete the npm package**
2. Deprecate: `npm deprecate cforge-kit@0.1.0 "Critical bug, use 0.1.1"`
3. Fix the bug
4. Release 0.1.1
5. Update CHANGELOG.md

## Success Metrics

| Metric | Target (6 months) |
|--------|-------------------|
| npm downloads | 1,000/month |
| GitHub stars | 100 |
| Issues resolved | < 7 days avg |
| Template usage | Track via npm |

## Release Blockers

| Blocker | Resolution |
|---------|------------|
| Git not initialized | Maintainer initializes git |
| GitHub repo not created | Maintainer creates repo |
| NPM_TOKEN not set | Maintainer adds secret |

## Verdict

**READY TO RELEASE** (pending git initialization)

The codebase has been audited and all critical issues have been fixed. The release plan is straightforward:
1. Initialize git
2. Push to GitHub
3. Create tag
4. CI/CD handles the rest

**Estimated time to release:** 30 minutes (git setup + tag push)