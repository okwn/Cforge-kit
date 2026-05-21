# CForge Kit for Cursor

This guide shows how to use CForge Kit from Cursor IDE via the CLI.

## Installation

Install globally:

```bash
npm install -g cforge-kit-mcp
```

## Using in Cursor

Use the Terminal in Cursor (View > Terminal) to run `cfk` commands.

## Useful Commands for Cursor

### Project Analysis

```bash
# Analyze current project
cfk inspect

# Check environment
cfk doctor

# Generate analysis plan
cfk analysis-plan
```

### Getting Recommendations

```bash
# C library recommendations
cfk recommend --language c --project-type library --platforms linux

# C++ service recommendations
cfk recommend --language cpp --project-type service --platforms linux,windows --json
```

### Scaffold Generation

```bash
# Create new C++ library
cfk scaffold --template cpp-library --target ./newlib

# Create new C CLI project
cfk scaffold --template c-cli --target ./newcli --write
```

### CMake Generation

```bash
# Generate CMake config
cfk cmake --project-name mylib --language cpp

# With JSON for parsing
cfk cmake --project-name mylib --language cpp --json
```

## Workflow Examples

### Starting a New C++ Project

1. Open terminal in Cursor
2. Run: `cfk recommend --language cpp --project-type library --platforms linux,macos,windows`
3. Use recommendations to set up project
4. Generate scaffold: `cfk scaffold --template cpp-library --target ./myproject --write`
5. Inspect generated: `cd myproject && cfk inspect`

### Analyzing Existing Project

1. Open terminal
2. Run: `cfk inspect --path . --json`
3. Check health score and recommendations
4. Get analysis plan: `cfk analysis-plan --json`

### Error Investigation

```bash
# Explain compiler error
cfk explain-diagnostic --diagnostic "your error here" --language cpp

# Get security plan
cfk security-plan --language cpp
```

## Terminal Integration

In Cursor's terminal, you can pipe CLI output:

```bash
# Get just the build system recommendation
cfk recommend --language cpp --project-type library --json | jq -r '.recommendation.buildSystem.type'

# Check if project has CI
cfk inspect --json | jq -r '.ci'
```

## Scripting in .cursorrules

You can define aliases or scripts in `.cursorrules`:

```json
{
  "customCommands": {
    "cfk-inspect": "cfk inspect --json",
    "cfk-doctor": "cfk doctor",
    "cfk-stack": "cfk recommend --language cpp --project-type library"
  }
}
```

## Integration with Cursor's AI Features

When using Cursor's AI chat, you can reference `cfk` output:

```
Based on the analysis from cfk inspect, recommend which static analysis
tools I should enable. Here's the output: [paste cfk output]
```

## Tips

- Use `--json` for machine parsing
- Use `--write` to actually create files (dry-run by default)
- Check exit codes: `cfk inspect; echo $?`
- All paths are validated against current directory

## Security

The CLI provides:
- No arbitrary shell execution
- Path traversal protection
- Dry-run default for writes
- No network access by default