# Contributing to CForge Kit

Thank you for your interest in contributing to CForge Kit!

## Development Workflow

### Prerequisites

- Node.js >= 18.0.0
- npm >= 9.0.0
- TypeScript 5.4+
- For template testing: cmake, clang, clang-tidy, cppcheck

### Setup

```bash
# Clone the repository
git clone https://github.com/cforge-kit/cforge-kit.git
cd cforge-kit

# Install dependencies
npm install

# Build TypeScript
npm run build

# Run tests
npm run test

# Lint
npm run lint
```

### Project Structure

```
cforge-kit/
├── src/           # TypeScript source code
│   ├── cli/       # CLI entry point and commands
│   ├── tools/     # MCP tool definitions
│   ├── prompts/   # MCP prompt templates
│   ├── resources/ # MCP resource templates
│   ├── schemas/   # Zod validation schemas
│   ├── shared/    # Shared utilities
│   └── utils/     # Utility functions
├── templates/     # C/C++ project templates
├── rules/         # Static analysis rule packs
├── docs/          # Documentation
└── tests/         # Test files
```

## Making Changes

### Branching

- Create a feature branch: `git checkout -b feature/my-feature`
- Use `main` as the base branch
- Keep changes focused and atomic

### Commit Messages

Follow conventional commits:

```
feat(cli): add new template command
fix(mcp): correct schema validation error
docs(readme): update installation instructions
test(schemas): add test for dependency plan schema
```

### Pull Requests

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Add tests if applicable
5. Ensure all tests pass
6. Update documentation if needed
7. Submit a pull request with a clear description

## Templates

### Adding a New Template

1. Create a new directory under `templates/`
2. Follow the template structure conventions
3. Include:
   - `CMakeLists.txt` or `Makefile`
   - Source files with appropriate includes
   - Documentation comments
4. Add template to the CLI registration
5. Add smoke test to `template-smoke-tests.yml`

### Template Requirements

- Must have a working build configuration
- Should include example source code
- Must have clear documentation
- Should follow the project's safety guidelines

## Rule Packs

### Adding a New Rule Pack

1. Create a new directory under `rules/`
2. Include configuration files for the tool
3. Document the rules in a README
4. Add tests if the rules affect tool behavior

## Documentation

- Update README.md if you add features
- Add architecture docs for significant changes
- Keep CHANGELOG.md updated for user-facing changes

## Testing

```bash
# Run all tests
npm run test

# Run tests in watch mode
npm run test:watch

# Run CLI smoke tests
node dist/cli/index.js doctor
```

## Code Style

- TypeScript strict mode is enabled
- ESLint rules must pass
- Use meaningful variable and function names
- Document public APIs with JSDoc where helpful

## Questions?

- Open an issue for bugs or feature requests
- Check existing issues before creating new ones
- Be respectful and follow the code of conduct