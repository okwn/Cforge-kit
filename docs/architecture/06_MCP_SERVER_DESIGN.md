# MCP Server Design - CForge Kit

## Overview

The CForge Kit MCP server exposes C/C++ domain knowledge, reusable prompts, and safe tools to AI agents through the Model Context Protocol (MCP). It provides a structured interface for agents to access C/C++ best practices without requiring them to have deep prior knowledge.

## Design Goals

1. **Knowledge Isolation**: Separate C and C++ skill systems to prevent cross-contamination
2. **Safety First**: Default dry-run behavior, path traversal prevention, no shell execution
3. **Structured Output**: All tools return structured JSON plus human-readable summaries
4. **Tool Validation**: Zod schemas for all tool inputs ensure type safety
5. **No Network Access**: Tools analyze and generate code but never make network calls

## Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                      MCP Client                              │
│                    (Claude Agent)                           │
└────────────────────────┬────────────────────────────────────┘
                         │ JSON-RPC (stdio)
┌────────────────────────▼────────────────────────────────────┐
│                   MCP Server                                 │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────────────┐   │
│  │  Resources  │  │   Prompts  │  │       Tools         │   │
│  │             │  │             │  │                     │   │
│  │ cfk:// URI  │  │ Parameter- │  │ Plan tools (dry-run)│   │
│  │ resolution  │  │ ized       │  │ Write tools         │   │
│  │             │  │ templates  │  │                     │   │
│  └──────┬──────┘  └──────┬──────┘  └──────────┬──────────┘   │
│         │                │                    │               │
│  ┌──────▼────────────────▼────────────────────▼──────────┐   │
│  │                   Schemas                            │   │
│  │           (Zod validation for all inputs)            │   │
│  └─────────────────────────┬────────────────────────────┘   │
│                            │                                 │
│  ┌─────────────────────────▼────────────────────────────┐   │
│  │              Utils (Path Security)                   │   │
│  │    validatePath, safeRead, safeWrite                  │   │
│  └────────────────────────────────────────────────────────┘   │
└──────────────────────────────────────────────────────────────┘
```

## Resources

Resources are read-only content accessed via `cfk://` URIs. They provide the knowledge base that agents consume.

### URI Scheme

```
cfk://<category>/<subcategory>
```

### Implemented Resources

| URI | Content | Source |
|-----|---------|--------|
| `cfk://skills/c/system` | C system prompt and conventions | `skills/c/system-prompt.md` |
| `cfk://skills/cpp/system` | C++ system prompt and conventions | `skills/cpp/system-prompt.md` |
| `cfk://skills/c/safety-checklist` | C security verification checklist | `skills/c/safety-checklist.md` |
| `cfk://skills/cpp/safety-checklist` | C++ safety verification checklist | `skills/cpp/safety-checklist.md` |
| `cfk://templates/index` | Available templates listing | Generated dynamically |
| `cfk://rules/clang-tidy` | Clang-tidy rules summary | Generated dynamically |
| `cfk://rules/sanitizers` | Sanitizer reference | Generated dynamically |
| `cfk://architecture/decision-tree` | Project type → toolchain decision guide | Generated dynamically |

### Resource Handler Behavior

1. Parse URI and validate format
2. Route to appropriate handler (file or dynamic)
3. Validate path stays within project root
4. Return content with MIME type

## Prompts

Prompts are parameterized templates that guide agents through common workflows.

### Available Prompts

| Prompt | Purpose | Required Arguments |
|--------|---------|-------------------|
| `create_c_project` | Create new C project | projectName, projectType, language |
| `create_cpp_project` | Create new C++ project | projectName, projectType, language |
| `review_c_project` | Review C project | projectPath |
| `review_cpp_project` | Review C++ project | projectPath |
| `modernize_cpp_project` | Modernize to current C++ | projectPath, targetStandard |
| `harden_c_project` | Add security hardening | projectPath |
| `design_c_api` | Design C API | projectName, apiStyle |
| `design_cpp_library` | Design C++ library | projectName, libraryType |
| `explain_compiler_error` | Explain diagnostics | diagnostic, compiler? |
| `create_cmake_project` | Create CMake project | projectName, projectType, language |

### Prompt Resolution

1. Validate prompt name against allowed list
2. Validate arguments against prompt-specific Zod schema
3. Generate template with interpolated arguments
4. Return as user message content

## Tools

Tools provide actionable capabilities. They follow a strict safety model.

### Tool Categories

#### Plan Tools (Dry-Run by Default)

| Tool | Description | Safety |
|------|-------------|--------|
| `cfk_inspect_project` | Analyze project structure | Read-only |
| `cfk_generate_scaffold` | Copy template files | Path-validated |
| `cfk_generate_cmake` | Generate CMake files | Dry-run default |
| `cfk_static_analysis_plan` | Generate analysis commands | No execution |
| `cfk_security_review_plan` | Generate security checklist | Read-only |

#### Write Tools (Require Confirmation)

| Tool | Description | Safety |
|------|-------------|--------|
| `cfk_recommend_stack` | Toolchain recommendations | No side effects |
| `cfk_explain_diagnostic` | Explain compiler errors | No side effects |
| `cfk_portability_matrix` | Platform compatibility | No side effects |
| `cfk_dependency_plan` | Dependency strategy | No side effects |

### Tool Response Format

All tools return structured JSON:

```typescript
interface ToolResult {
  success: boolean;
  data?: unknown;
  error?: string;
  summary: string;
  dryRun?: boolean;
}
```

### Safety Mechanisms

1. **Path Validation**: All file paths validated against project root
2. **Path Traversal Prevention**: `..` and absolute paths blocked
3. **Dry-Run Default**: Most tools log what they would do
4. **No Shell Execution**: Tools never call exec() or system()
5. **Schema Validation**: All inputs validated with Zod

## Schema System

Every tool input is validated by a Zod schema:

```typescript
// Example: Scaffold input schema
export const GenerateScaffoldInputSchema = z.object({
  template: z.enum([...valid templates...]),
  targetPath: z.string(),
  dryRun: z.boolean().default(true),
});
```

Benefits:
- Compile-time type inference
- Runtime validation with descriptive errors
- Documentation via schema descriptions

## File Structure

```
src/
├── index.ts              # Main server entry point
├── schemas/
│   └── index.ts          # All Zod schemas
├── resources/
│   └── index.ts          # Resource handlers
├── prompts/
│   └── index.ts          # Prompt definitions
├── tools/
│   └── index.ts          # Tool implementations
└── utils/
    └── path-utils.ts     # Path traversal prevention
```

## Testing Strategy

### Schema Validation Tests

- Valid input accepted
- Invalid input rejected
- Defaults applied correctly
- Error messages descriptive

### Path Security Tests

- Path traversal blocked
- Absolute paths validated
- Read-only operations safe
- Dry-run logging works

### Tool Tests

- Each tool handles valid input
- Error cases return structured errors
- Dry-run behavior consistent
- Response format correct

## Integration with Agent Runtime

The server communicates over stdio using JSON-RPC 2.0:

```typescript
// Server initialization
{ method: "initialize", params: { capabilities: { resources: {}, tools: {}, prompts: {} } } }

// Resource operations
{ method: "resources/list" }
{ method: "resources/read", params: { uri: "cfk://skills/c/system" } }

// Prompt operations
{ method: "prompts/list" }
{ method: "prompts/get", params: { name: "create_c_project", arguments: {...} } }

// Tool operations
{ method: "tools/list" }
{ method: "tools/call", params: { name: "cfk_inspect_project", arguments: {...} } }
```

## Security Considerations

1. **No Arbitrary File Access**: Paths validated and bounded to project root
2. **No Command Execution**: Tools analyze and generate, never execute
3. **No Network Access**: Server is purely local
4. **Structured Output**: All responses are parseable JSON
5. **Fail-Safe Defaults**: Dry-run prevents accidental writes

## Extension Points

### Adding New Resources

1. Add URI to `ResourceUriSchema`
2. Add path mapping in `RESOURCE_MAP`
3. Or add handler in `getResource()` for dynamic content

### Adding New Prompts

1. Add template function in `PROMPTS`
2. Add schema in `schemas/index.ts`
3. Register validation in `validatePromptArgs()`

### Adding New Tools

1. Add Zod schema in `schemas/index.ts`
2. Implement tool function in `tools/index.ts`
3. Register in `TOOLS` registry
4. Add tool definition in `ListToolsRequestSchema` handler

## Limitations

1. **Single Project Context**: Server operates on current working directory
2. **No Persistent State**: Each session is independent
3. **No Network Resources**: Cannot fetch external documentation
4. **Template Files**: Must exist in `templates/` directory
5. **Skill Files**: Must exist in `skills/` directory

## Future Enhancements

- Resource URI aliasing (`cfk://latest/c` → `cfk://skills/c/system`)
- Cached compilation database analysis
- Interactive scaffolding (ask questions before generating)
- Multi-project workspace support