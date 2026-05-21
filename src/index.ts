// CForge Kit MCP Server - Main Entry Point

import { Server } from '@modelcontextprotocol/sdk/server/index.js';
import { StdioServerTransport } from '@modelcontextprotocol/sdk/server/stdio.js';
import {
  CallToolRequestSchema,
  ListResourcesRequestSchema,
  ListToolsRequestSchema,
  ListPromptsRequestSchema,
  GetPromptRequestSchema,
  ReadResourceRequestSchema,
} from '@modelcontextprotocol/sdk/types.js';

import { z } from 'zod';
import { getResource, listResources } from './resources/index.js';
import { getPrompt, listPrompts, validatePromptArgs } from './prompts/index.js';
import { TOOLS } from './tools/index.js';
import {
  ResourceUriSchema,
  PromptNameSchema,
} from './schemas/index.js';

const server = new Server(
  {
    name: 'cforge-kit-mcp',
    version: '0.1.0',
  },
  {
    capabilities: {
      resources: {},
      tools: {},
      prompts: {},
    },
  }
);

// =============================================================================
// Resource Handlers
// =============================================================================

server.setRequestHandler(ListResourcesRequestSchema, async () => {
  return {
    resources: listResources().map(r => ({
      uri: r.uri,
      mimeType: r.mimeType,
    })),
  };
});

server.setRequestHandler(ReadResourceRequestSchema, async (request) => {
  const uri = request.params.uri as string;
  const parseResult = ResourceUriSchema.safeParse(uri);

  if (!parseResult.success) {
    throw new Error(`Unknown resource URI: ${uri}`);
  }

  const resource = getResource(uri);
  if (!resource) {
    throw new Error(`Resource not found: ${uri}`);
  }

  return {
    contents: [
      {
        uri: resource.uri,
        mimeType: resource.mimeType,
        text: resource.content,
      },
    ],
  };
});

// =============================================================================
// Prompt Handlers
// =============================================================================

server.setRequestHandler(ListPromptsRequestSchema, async () => {
  return {
    prompts: listPrompts().map(p => ({
      name: p.name,
      description: p.description,
    })),
  };
});

server.setRequestHandler(GetPromptRequestSchema, async (request) => {
  const name = request.params.name as string;
  const args = request.params.arguments as Record<string, unknown> | undefined;

  // Validate prompt name
  const nameParse = PromptNameSchema.safeParse(name);
  if (!nameParse.success) {
    throw new Error(`Unknown prompt: ${name}`);
  }

  // Validate arguments
  const argsResult = validatePromptArgs(name, args || {});
  if (!argsResult.success) {
    throw new Error(`Invalid arguments: ${argsResult.error}`);
  }

  const prompt = getPrompt(name, argsResult.args);
  if (!prompt) {
    throw new Error(`Prompt not found: ${name}`);
  }

  return {
    messages: [
      {
        role: 'user',
        content: {
          type: 'text',
          text: prompt.template,
        },
      },
    ],
  };
});

// =============================================================================
// Tool Handlers
// =============================================================================

server.setRequestHandler(ListToolsRequestSchema, async () => {
  return {
    tools: [
      {
        name: 'cfk_inspect_project',
        description: 'Inspect a C/C++ project structure and produce a health summary. Detects build system, tests, tooling, and CI.',
        inputSchema: {
          type: 'object',
          properties: {
            projectPath: { type: 'string', description: 'Path to project root' },
            dryRun: { type: 'boolean', description: 'If true, return plan without executing', default: true },
          },
          required: ['projectPath'],
        },
      },
      {
        name: 'cfk_recommend_stack',
        description: 'Recommend build system, testing framework, and static analysis tools for a C/C++ project.',
        inputSchema: {
          type: 'object',
          properties: {
            language: { type: 'string', enum: ['c', 'cpp'], description: 'Programming language' },
            projectType: { type: 'string', enum: ['library', 'cli', 'service', 'embedded', 'game', 'header-only'], description: 'Type of project' },
            platforms: { type: 'array', items: { type: 'string', enum: ['linux', 'macos', 'windows', 'freebsd', 'wasm'] }, description: 'Target platforms', default: ['linux', 'macos', 'windows'] },
            constraints: {
              type: 'object',
              properties: {
                noDynamicAllocation: { type: 'boolean' },
                noExceptions: { type: 'boolean' },
                noRtti: { type: 'boolean' },
                singleThreaded: { type: 'boolean' },
                minimalDeps: { type: 'boolean' },
              },
            },
          },
          required: ['language', 'projectType'],
        },
      },
      {
        name: 'cfk_generate_scaffold',
        description: 'Generate project scaffold from CForge Kit templates. Dry-run by default.',
        inputSchema: {
          type: 'object',
          properties: {
            template: { type: 'string', enum: ['c-library', 'c-cli', 'c-embedded', 'c-safe-buffer-demo', 'cpp-library', 'cpp-cli', 'cpp-service-core', 'cpp-cmake-vcpkg', 'cpp-cmake-conan', 'cpp-header-only', 'cpp-modules-experimental', 'cpp-game-core'], description: 'Template name' },
            targetPath: { type: 'string', description: 'Target directory path' },
            dryRun: { type: 'boolean', description: 'If true, return file plan without creating', default: true },
          },
          required: ['template', 'targetPath'],
        },
      },
      {
        name: 'cfk_generate_cmake',
        description: 'Generate CMakeLists.txt and CMakePresets.json for a C/C++ project. Dry-run by default.',
        inputSchema: {
          type: 'object',
          properties: {
            projectName: { type: 'string', description: 'Name of the project' },
            language: { type: 'string', enum: ['c', 'cpp'] },
            targets: {
              type: 'array',
              items: {
                type: 'object',
                properties: {
                  name: { type: 'string' },
                  type: { type: 'string', enum: ['executable', 'library', 'interface'] },
                  sources: { type: 'array', items: { type: 'string' } },
                  linkLibraries: { type: 'array', items: { type: 'string' } },
                },
                required: ['name', 'type'],
              },
            },
            options: {
              type: 'object',
              properties: {
                enableTesting: { type: 'boolean', default: true },
                enableSanitizers: { type: 'boolean', default: false },
                enableLTO: { type: 'boolean', default: false },
                cStandard: { type: 'string', enum: ['c11', 'c17', 'c23'], default: 'c17' },
                cppStandard: { type: 'string', enum: ['c++14', 'c++17', 'c++20', 'c++23'], default: 'c++17' },
              },
            },
            dryRun: { type: 'boolean', default: true },
          },
          required: ['projectName', 'language', 'targets'],
        },
      },
      {
        name: 'cfk_static_analysis_plan',
        description: 'Generate static analysis plan with clang-tidy, cppcheck, and sanitizer commands.',
        inputSchema: {
          type: 'object',
          properties: {
            projectPath: { type: 'string', description: 'Path to project root' },
            tools: { type: 'array', items: { type: 'string', enum: ['clang-tidy', 'cppcheck', 'iwyu', 'sanitizers'] }, description: 'Tools to include' },
            dryRun: { type: 'boolean', default: true },
          },
          required: ['projectPath'],
        },
      },
      {
        name: 'cfk_security_review_plan',
        description: 'Generate C/C++ specific security review checklist.',
        inputSchema: {
          type: 'object',
          properties: {
            language: { type: 'string', enum: ['c', 'cpp'] },
            projectPath: { type: 'string', description: 'Optional path to project' },
          },
          required: ['language'],
        },
      },
      {
        name: 'cfk_explain_diagnostic',
        description: 'Explain compiler/linker diagnostics and propose fixes.',
        inputSchema: {
          type: 'object',
          properties: {
            diagnostic: { type: 'string', description: 'Compiler/linker error or warning message' },
            compiler: { type: 'string', enum: ['gcc', 'clang', 'msvc'] },
            language: { type: 'string', enum: ['c', 'cpp'] },
          },
          required: ['diagnostic'],
        },
      },
      {
        name: 'cfk_portability_matrix',
        description: 'Produce GCC/Clang/MSVC/Linux/macOS/Windows portability considerations.',
        inputSchema: {
          type: 'object',
          properties: {
            language: { type: 'string', enum: ['c', 'cpp'] },
            features: { type: 'array', items: { type: 'string' } },
          },
          required: ['language'],
        },
      },
      {
        name: 'cfk_dependency_plan',
        description: 'Recommend Conan/vcpkg/pkg-config/FetchContent/vendor strategy.',
        inputSchema: {
          type: 'object',
          properties: {
            dependencies: { type: 'array', items: { type: 'object', properties: { name: { type: 'string' }, version: { type: 'string' } }, required: ['name'] } },
            manager: { type: 'string', enum: ['conan', 'vcpkg', 'pkg-config', 'fetch-content', 'vendor'] },
            language: { type: 'string', enum: ['c', 'cpp'] },
            platform: { type: 'string', enum: ['linux', 'macos', 'windows', 'cross-compile'], default: 'linux' },
          },
          required: ['dependencies', 'language'],
        },
      },
    ],
  };
});

server.setRequestHandler(CallToolRequestSchema, async (request) => {
  const toolName = request.params.name as keyof typeof TOOLS;
  const args = request.params.arguments as unknown;

  const tool = TOOLS[toolName];
  if (!tool) {
    throw new Error(`Unknown tool: ${toolName}`);
  }

  try {
    const result = await tool(args);

    // Format result for MCP response
    const content = result.success
      ? [
          {
            type: 'text' as const,
            text: JSON.stringify(
              {
                success: result.success,
                summary: result.summary,
                ...(result.dryRun !== undefined && { dryRun: result.dryRun }),
                data: result.data,
              },
              null,
              2
            ),
          },
        ]
      : [
          {
            type: 'text' as const,
            text: JSON.stringify({
              success: false,
              error: result.error,
              summary: result.summary,
            }),
          },
        ];

    return {
      content,
      isError: !result.success,
    };
  } catch (err) {
    return {
      content: [
        {
          type: 'text' as const,
          text: JSON.stringify({
            success: false,
            error: err instanceof Error ? err.message : 'Unknown error',
          }),
        },
      ],
      isError: true,
    };
  }
});

// =============================================================================
// Start Server
// =============================================================================

async function main() {
  const transport = new StdioServerTransport();
  await server.connect(transport);
  console.error('CForge Kit MCP Server started');
}

main().catch((err) => {
  console.error('Failed to start MCP server:', err);
  process.exit(1);
});