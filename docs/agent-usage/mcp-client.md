# MCP Client Usage Guide

This document explains how MCP clients should connect to and use the CForge Kit MCP server.

## Overview

The CForge Kit MCP server exposes C/C++ knowledge, reusable prompts, and safe tools to agents through the Model Context Protocol (MCP). It follows a strict safety model where tools are primarily "plan-only" (dry-run by default) and never execute arbitrary shell commands.

## Connection

### Standard Input/Output (stdio)

The server communicates over stdio using JSON-RPC messages:

```typescript
// Initialize the connection
{
  jsonrpc: "2.0",
  id: 1,
  method: "initialize",
  params: {
    protocolVersion: "2024-11-05",
    capabilities: { resources: {}, tools: {}, prompts: {} },
    clientInfo: { name: "my-agent", version: "1.0.0" }
  }
}
```

### Server Discovery

The server is typically invoked by the agent runtime:

```bash
node dist/index.js
```

## Resources

Resources are read-only content exposed via `cfk://` URIs. Clients list and read resources:

### List Resources

```json
{
  "jsonrpc": "2.0",
  "id": 1,
  "method": "resources/list"
}
```

**Response:**
```json
{
  "resources": [
    { "uri": "cfk://skills/c/system", "mimeType": "text/markdown" },
    { "uri": "cfk://skills/cpp/system", "mimeType": "text/markdown" },
    { "uri": "cfk://skills/c/safety-checklist", "mimeType": "text/markdown" },
    { "uri": "cfk://skills/cpp/safety-checklist", "mimeType": "text/markdown" },
    { "uri": "cfk://templates/index", "mimeType": "text/markdown" },
    { "uri": "cfk://rules/clang-tidy", "mimeType": "text/markdown" },
    { "uri": "cfk://rules/sanitizers", "mimeType": "text/markdown" },
    { "uri": "cfk://architecture/decision-tree", "mimeType": "text/markdown" }
  ]
}
```

### Read Resource

```json
{
  "jsonrpc": "2.0",
  "id": 2,
  "method": "resources/read",
  "params": { "uri": "cfk://skills/c/system" }
}
```

## Prompts

Prompts are parameterized templates. List available prompts:

```json
{
  "jsonrpc": "2.0",
  "id": 1,
  "method": "prompts/list"
}
```

**Response:**
```json
{
  "prompts": [
    { "name": "create_c_project", "description": "Create a new C project..." },
    { "name": "create_cpp_project", "description": "Create a new C++ project..." },
    { "name": "review_c_project", "description": "Perform comprehensive C code review..." },
    { "name": "review_cpp_project", "description": "Perform comprehensive C++ code review..." },
    { "name": "modernize_cpp_project", "description": "Modernize C++ project..." },
    { "name": "harden_c_project", "description": "Add security hardening..." },
    { "name": "design_c_api", "description": "Design a type-safe C API..." },
    { "name": "design_cpp_library", "description": "Design a modern C++ library..." },
    { "name": "explain_compiler_error", "description": "Explain compiler/linker errors..." },
    { "name": "create_cmake_project", "description": "Create a CMake-based project..." }
  ]
}
```

### Get Prompt

```json
{
  "jsonrpc": "2.0",
  "id": 3,
  "method": "prompts/get",
  "params": {
    "name": "create_c_project",
    "arguments": {
      "projectName": "my_library",
      "projectType": "library",
      "language": "c"
    }
  }
}
```

**Response:**
```json
{
  "messages": [
    {
      "role": "user",
      "content": {
        "type": "text",
        "text": "# Create C Project Prompt\n\n## Context\nYou are building a C project..."
      }
    }
  ]
}
```

## Tools

Tools provide actionable capabilities. List available tools:

```json
{
  "jsonrpc": "2.0",
  "id": 1,
  "method": "tools/list"
}
```

### Available Tools

| Tool | Description | Dry-Run Default |
|------|-------------|-----------------|
| `cfk_inspect_project` | Inspect project structure | Yes |
| `cfk_recommend_stack` | Recommend toolchain | No |
| `cfk_generate_scaffold` | Generate from template | Yes |
| `cfk_generate_cmake` | Generate CMakeLists | Yes |
| `cfk_static_analysis_plan` | Static analysis commands | Yes |
| `cfk_security_review_plan` | Security checklist | No |
| `cfk_explain_diagnostic` | Explain compiler errors | No |
| `cfk_portability_matrix` | Platform compatibility | No |
| `cfk_dependency_plan` | Dependency strategy | No |

### Call Tool

```json
{
  "jsonrpc": "2.0",
  "id": 4,
  "method": "tools/call",
  "params": {
    "name": "cfk_recommend_stack",
    "arguments": {
      "language": "cpp",
      "projectType": "library",
      "platforms": ["linux", "windows"]
    }
  }
}
```

**Response:**
```json
{
  "content": [
    {
      "type": "text",
      "text": "{\"success\":true,\"summary\":\"Recommended stack for cpp library project\",\"data\":{\"language\":{\"standard\":\"C++17\",...}}}"
    }
  ]
}
```

### Tool Response Format

All tools return structured JSON with:

```json
{
  "success": true,
  "summary": "Human-readable summary",
  "dryRun": false,
  "data": {
    // Tool-specific data
  }
}
```

On error:

```json
{
  "success": false,
  "error": "Error description",
  "summary": "What failed"
}
```

## Safety Model

### Dry-Run by Default

Most tools default to `dryRun: true` and log what they would do without executing:

```json
{
  "name": "cfk_generate_scaffold",
  "arguments": {
    "template": "cpp-library",
    "targetPath": "./myproject",
    "dryRun": true
  }
}
```

### Path Traversal Prevention

All file paths are validated against the project root. Path traversal attempts (`../`, absolute paths outside project) are blocked.

### No Shell Execution

The server never executes shell commands from user input. All operations are:

- Read-only analysis
- Code/plan generation
- Structured recommendations

## Example: Complete Agent Workflow

```typescript
// 1. Initialize MCP session
await send({ method: "initialize", params: {...} });

// 2. List available resources
await send({ method: "resources/list" });

// 3. Read skill file
await send({ method: "resources/read", params: { uri: "cfk://skills/c/system" } });

// 4. Get scaffold prompt
await send({
  method: "prompts/get",
  params: { name: "create_c_project", arguments: { projectName: "mylib", ... } }
});

// 5. Generate scaffold (dry-run)
await send({
  method: "tools/call",
  params: { name: "cfk_generate_scaffold", arguments: { template: "c-library", targetPath: "./mylib", dryRun: true } }
});

// 6. Generate actual scaffold
await send({
  method: "tools/call",
  params: { name: "cfk_generate_scaffold", arguments: { template: "c-library", targetPath: "./mylib", dryRun: false } }
});

// 7. Inspect generated project
await send({
  method: "tools/call",
  params: { name: "cfk_inspect_project", arguments: { projectPath: "./mylib" } }
});
```

## Error Handling

The server returns errors as JSON-RPC errors:

```json
{
  "jsonrpc": "2.0",
  "id": 5,
  "error": {
    "code": -32602,
    "message": "Invalid arguments: Invalid template name"
  }
}
```

Standard error codes:

| Code | Meaning |
|------|---------|
| -32600 | Invalid Request |
| -32602 | Invalid Parameters |
| -32603 | Internal Error |

## Session Lifecycle

```typescript
// Initialize
{ method: "initialize", ... }  // Client -> Server
{ id: 1, result: { protocolVersion: "2024-11-05", ... } }  // Server -> Client

// Notifications (optional)
{ method: "notifications/initialized" }  // Client -> Server

// ... normal operations ...

// Terminate by closing stdio connection
```