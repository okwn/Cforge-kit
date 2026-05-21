# Clang-Format Rule Packs for CForge Kit

This directory contains pre-configured `.clang-format` files for various coding styles and project requirements.

## Files

| File | Style | Use Case |
|------|-------|----------|
| `google-ish.yaml` | Google C++ Style | C++ projects following Google style guide |
| `llvm-ish.yaml` | LLVM / CLang | Default LLVM/Clang project style (MVP default) |
| `microsoft-ish.yaml` | Microsoft | Windows/C++ projects following MS style |
| `compact-library.yaml` | Compact | Libraries where header size matters |

## Profiles

### MVP Default Profile: `llvm-ish.yaml`

Recommended for most projects. Provides:
- 4-space indentation
- Linux-style brace placement
- Moderate line length (120)
- LLVM naming conventions

### Production Strict Profile

For production C++ projects, layer additional checks:
```bash
clang-format - style=llvm - lines=100 - assume-filename=.clang-format
```

### Style Comparison

| Setting | google-ish | llvm-ish | microsoft-ish | compact-library |
|---------|------------|----------|---------------|----------------|
| IndentWidth | 2 | 4 | 4 | 2 |
| ColumnLimit | 80 | 120 | 120 | 100 |
| BinPackArguments | false | true | true | true |
| PointerAlignment | Left | Right | Right | Right |
| DerivePointerAlignment | true | false | false | false |

## Agent Instructions

### When to Apply
- **New C++ project**: Apply during `cfk_generate_scaffold` if no existing format
- **Code review**: Check formatting before review
- **PR preparation**: Ensure all new files match project style
- **Legacy migration**: Apply via `find src/ -name "*.cpp" -o -name "*.h" | xargs clang-format -i`

### How Strict to Be
- **MVP/dev**: Warnings allowed, auto-fix encouraged
- **CI gating**: Fail on style violations, no auto-fix
- **Library**: Strict formatting, auto-fix on commit

### What NOT to Auto-Fix
- **Large diffs**: If a file has >50% formatting changes, ask for human review
- **Generated code**: Don't format auto-generated files
- **Third-party**: Don't reformat external vendored code
- **Historic files**: Don't reformat files with significant history (>100 commits)

### When to Ask for Human Review
1. The file has significant review history that would be obscured
2. The formatting change crosses semantic boundaries
3. The project has custom style overrides not in these files
4. Namespace or include organization changes would break references

## Usage

```bash
# Format a single file
clang-format -i -style=file src/my_file.cpp

# Format all source files
find src -name "*.cpp" -o -name "*.h" | xargs clang-format -i -style=file

# Check without modifying (CI mode)
clang-format --dry-run -Werror -style=file src/*.cpp

# Generate a .clang-format from a specific style
clang-format -style=llvm -dump-config > .clang-format
```

## Migration Strategy

1. Apply format to new files only (CI check)
2. Batch format changed files per PR
3. Full codebase format in dedicated PRs with `git blame` ignore
4. Document any project-specific overrides in `.clang-format-local`