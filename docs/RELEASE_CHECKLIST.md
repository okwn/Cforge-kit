# Release Checklist

Use this checklist before each release to ensure all requirements are met.

## Pre-Release Phase

### Code Quality
- [ ] All TypeScript compiles without errors: `npm run build`
- [ ] ESLint passes with no errors: `npm run lint`
- [ ] All tests pass: `npm run test`
- [ ] CLI smoke tests work:
  - [ ] `cfk doctor` runs successfully
  - [ ] `cfk templates` lists all templates
  - [ ] `cfk inspect .` works on the project itself

### Template Validation
- [ ] c-cli template smoke test passes
- [ ] c-library template smoke test passes
- [ ] cpp-cli template smoke test passes
- [ ] cpp-library template smoke test passes
- [ ] cpp-service-core template smoke test passes

### Documentation
- [ ] README.md is up to date with all features
- [ ] CHANGELOG.md reflects all changes since last release
- [ ] LICENSE is present and current
- [ ] SECURITY.md is complete
- [ ] CONTRIBUTING.md is present
- [ ] CODE_OF_CONDUCT.md is present

### Architecture Docs
- [ ] docs/architecture/09_SECURITY_MODEL.md exists
- [ ] docs/architecture/10_RELEASE_AND_DISTRIBUTION.md exists
- [ ] docs/architecture/11_FUTURE_ROADMAP.md exists

### Package Validation
- [ ] `npm pack --dry-run` succeeds
- [ ] package.json files whitelist is correct
- [ ] No sensitive data in published files

## Git Requirements
- [ ] Version bumped in package.json (semver)
- [ ] CHANGELOG.md updated with version and date
- [ ] Git tag created: `git tag v0.x.x`
- [ ] All changes committed
- [ ] Git history is clean (no WIP commits)

## GitHub Actions
- [ ] CI workflow passes on main
- [ ] Template smoke tests pass
- [ ] Release workflow tested (or dry-run)

## npm Publishing
- [ ] npm account has publish access
- [ ] 2FA enabled on npm account
- [ ] Package name is correct and available
- [ ] Pre-release tag used if not production-ready

## Post-Release
- [ ] GitHub release created with changelog
- [ ] npm package published and verified
- [ ] GitHub Actions release workflow completed
- [ ] Announced in relevant channels

## Hotfix Process
If a critical bug is found post-release:
1. Create fix branch from the release tag
2. Apply minimal fix
3. Run full test suite
4. Create hotfix tag: `git tag v0.x.x-hotfix.1`
5. Follow expedited review process
6. Publish patch version

## Rollback Plan
If a release causes issues:
1. Do not delete the npm package
2. yank the bad version: `npm deprecate <package>@<version> "<reason>"`
3. Tag a fix commit as the next patch version
4. Publish patch version with fix
5. Update CHANGELOG.md with rollback notes