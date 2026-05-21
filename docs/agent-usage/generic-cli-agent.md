# Using CForge Kit CLI from Generic CLI Agents

This guide shows how to integrate the `cfk` CLI with any AI agent that can execute shell commands.

## Overview

The `cfk` CLI exposes CForge Kit capabilities without requiring MCP client setup. Agents can use it via standard shell execution.

## Command Mapping

| Agent Task | CLI Command |
|------------|-------------|
| Check environment | `cfk doctor` |
| Analyze project | `cfk inspect --path /project` |
| Get recommendations | `cfk recommend --language cpp --project-type library` |
| Generate scaffold | `cfk scaffold --template cpp-library --target /project --write` |
| Static analysis plan | `cfk analysis-plan --path /project` |
| Security review plan | `cfk security-plan --language cpp` |
| Explain error | `cfk explain-diagnostic --diagnostic "segmentation fault"` |
| List templates | `cfk templates` |
| List rules | `cfk rules` |

## JSON Output Mode

For programmatic parsing, use `--json`:

```bash
cfk recommend --language cpp --project-type library --platforms linux,macos --json
```

Output:
```json
{
  "success": true,
  "language": "cpp",
  "recommendation": {
    "buildSystem": {"type": "CMake", "version": "3.21+"},
    "testing": {"framework": "Catch2"},
    "staticAnalysis": ["clang-tidy", "cppcheck"]
  }
}
```

## Dry-Run Mode

Write operations are dry-run by default. Use `--write` to actually modify files:

```bash
# Dry-run (default)
cfk scaffold --template cpp-library --target ./newproject

# Actually create files
cfk scaffold --template cpp-library --target ./newproject --write

# Scaffold with init
cfk init --name myproject --language cpp --project-type library --write
```

## Agent Workflow Examples

### Project Initialization

```bash
# 1. Check environment
cfk doctor --json

# 2. Get recommendations
cfk recommend --language cpp --project-type library --platforms linux,windows --json

# 3. Create scaffold
cfk scaffold --template cpp-library --target ./myproject --write

# 4. Inspect generated project
cd myproject && cfk inspect --json
```

### Static Analysis Setup

```bash
# Generate analysis plan
cfk analysis-plan --path /project --tools clang-tidy,cppcheck --json

# Get security review plan
cfk security-plan --language cpp --json

# Generate clang-tidy config
cfk cmake --project-name mylib --language cpp --json
```

### Error Investigation

```bash
# Explain a compiler error
cfk explain-diagnostic --diagnostic "undefined reference to main" --compiler gcc --language c --json
```

## Path Handling

The CLI validates all paths against the current working directory. This prevents path traversal attacks.

- Absolute paths must be under current directory
- `..` traversal is blocked
- Paths outside project are rejected

## Integration Pattern for Agents

```bash
# Store result in variable
RESULT=$(cfk recommend --language cpp --project-type library --json)
echo "$RESULT" | jq '.recommendation.buildSystem'

# Check for errors
if cfk inspect --path /project --json | jq '.success' | grep -q true; then
  echo "Project OK"
fi
```

## Best Practices

1. **Always use `--json`** for machine parsing
2. **Check exit codes**: `cfk doctor; echo $?`
3. **Use `--write` explicitly** to avoid accidental file creation
4. **Validate paths** before passing to other tools

## Security Notes

- No arbitrary shell execution
- No network access by default
- Path traversal protection on all file operations
- Dry-run default for write operations

## Getting Help

```bash
cfk --help
cfk <command> --help
```