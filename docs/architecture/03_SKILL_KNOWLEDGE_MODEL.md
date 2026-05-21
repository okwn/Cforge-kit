# CForge Kit Skill Knowledge Base

## Overview

The CForge Kit skill knowledge base is a structured collection of domain knowledge files that guide agents when building C and C++ projects. Rather than requiring agents to rely solely on training data, the skill files provide explicit, operational guidance tailored to this toolkit's conventions, project structure, and tooling.

---

## Purpose: How Skill Files Are Consumed by Agents

Skill files are read by agents before or during task execution to inform their decisions. When an agent receives a task such as "build a new C library" or "create a C++ CLI tool," it reads the relevant skill file(s) to understand:

- What conventions and patterns this toolkit expects
- Which commands to run and in what order
- What files must be created and where
- How to validate that the output is correct
- What quality bar the output must meet

Skill files are not executable scripts. They are reference documents that describe behavior, standards, and procedures in prose and code examples. An agent integrates this knowledge with its reasoning to produce compliant output.

Agents do not need to read every skill file for every task. They read the files relevant to their current goal, following the skill selection guidelines described in this document.

---

## Organization Structure

```
skills/
├── c/
│   ├── system-prompt.md          # Entry point for all C tasks
│   ├── 01_Project_Startup.md     # New C project workflow
│   ├── 02_Build_System.md        # Makefile, CMake, meson conventions
│   ├── 03_Testing_Framework.md   # C test setup (Unity, Check, etc.)
│   ├── 04_Debugging_Profile.md   # Debugging tools and workflows
│   └── 05_Performance_Guide.md  # Profiling and optimization
└── cpp/
    ├── system-prompt.md          # Entry point for all C++ tasks
    ├── 01_Project_Startup.md     # New C++ project workflow
    ├── 02_Build_System.md        # CMake, vcpkg, conan conventions
    ├── 03_Testing_Framework.md  # C++ test setup (Catch2, GTest)
    ├── 04_Debugging_Profile.md   # Debugging tools and workflows
    ├── 05_Performance_Guide.md   # Profiling and optimization
    └── 06_STL_Usage.md           # Standard library conventions
```

### Directory Responsibilities

| Directory | Language Family | Entry Point |
|-----------|----------------|-------------|
| `skills/c/` | C | `system-prompt.md` |
| `skills/cpp/` | C and C++ (when C++ is specified) | `system-prompt.md` |

The `skills/c/` directory contains skill files specific to pure C development. The `skills/cpp/` directory covers C++-specific concerns. When a task spans both languages (for example, a C library with C++ bindings), agents should read the relevant files from both directories.

---

## File Naming Conventions

Each skill file follows a two-part naming scheme: a zero-padded sequence number followed by a descriptive title.

```
NN_<Descriptive_Title>.md
```

- **Sequence number (`NN_`)** indicates the reading order for sequential workflows. Files with lower numbers should be read first when following a linear workflow.
- **Descriptive title** uses `Upper_Snake_Case` and summarizes the file's scope.

### File Suffixes

| Suffix | File Type | Description |
|--------|-----------|-------------|
| `system-prompt.md` | Entry point | Primary file agents read first; contains high-level orientation and links to other files |
| `NN_<Topic>.md` | Topic file | Detailed guidance on a specific aspect of the development workflow |

---

## What Each File Covers

### C Skills (`skills/c/`)

**`system-prompt.md`**
- C language philosophy and coding principles upheld in this kit
- Overview of the C project structure
- List of available skill files and when to read each one
- Conventions for error handling, memory management, and API design
- Summary of the toolchain (compiler, debugger, profiler)

**`01_Project_Startup.md`**
- Scaffolding a new C project from scratch
- Directory layout (src/, include/, tests/, build/)
- Initializing a new library vs. application
- Creating the first Makefile or build configuration
- Setting up a git repository with appropriate .gitignore

**`02_Build_System.md`**
- Makefile conventions and standards used by this kit
- When to use CMake vs. Meson vs. raw Make
- Build variable naming conventions
- Compiler flag standards (warning flags, optimization levels)
- Cross-platform build considerations
- Incremental and parallel builds (`make -j`)

**`03_Testing_Framework.md`**
- Selecting a test framework (Unity, Check, CMocka)
- Setting up a test suite in the `tests/` directory
- Writing and organizing tests
- Running tests via `make test` or a test runner target
- Coverage reports with gcov/lcov
- Continuous integration test execution

**`04_Debugging_Profile.md`**
- Debugging with GDB and LLDB
- Setting up debug builds (`-g -O0`)
- Using Valgrind for memory error detection (memcheck, helgrind)
- Common C bugs and how the kit expects them to be caught
- Debugging build-time errors
- Post-mortem debugging with core dumps

**`05_Performance_Guide.md`**
- Profiling with gprof, perf, and Valgrind (callgrind)
- Identifying hotspots and memory bandwidth issues
- Compiler optimization flags and their effects (`-O2`, `-O3`, `-march=native`)
- Link-time optimization (LTO) conventions
- Benchmarking with a variety of input sizes
- Cache optimization principles

### C++ Skills (`skills/cpp/`)

**`system-prompt.md`**
- C++ language philosophy and coding principles
- Overview of the C++ project structure
- List of available skill files and when to read each one
- RAII conventions, smart pointer usage, and ownership semantics
- STL usage standards and this kit's opinions on modern C++

**`01_Project_Startup.md`**
- Scaffolding a new C++ project
- Directory layout and when to use src/, lib/, apps/
- CMake minimum version and policy settings
- Integrating vcpkg or Conan for dependency management
- Initializing a library vs. application project
- Setting up the first `CMakeLists.txt`

**`02_Build_System.md`**
- CMake best practices and this kit's conventions
- Target-based build design (add_library, add_executable)
- Exporting and installing targets
- Finding packages with find_package
- Cross-platform and cross-compiler considerations
- Testing via CTest

**`03_Testing_Framework.md`**
- Test framework selection (Catch2, GoogleTest, doctest)
- Setting up tests within the CMake build
- Writing and organizing C++ tests
- Mocking and stubbing approaches
- Running tests and interpreting output
- Coverage with LLVM's Source Medic or gcov

**`04_Debugging_Profile.md`**
- Debugging C++ with GDB and LLDB
- Understanding STL container representations in debuggers
- Smart pointer tracking in debuggers
- Using AddressSanitizer and UndefinedBehaviorSanitizer
- Debugging template instantiation issues
- Core dump analysis

**`05_Performance_Guide.md`**
- Profiling C++ applications with perf, Valgrind, and Intel VTune
- Understanding RTTI and vtable overhead
- Move semantics and return value optimization
- Inline functions and compile-time computation
- Cache-friendly data structures
- Measuring and improving compilation time

**`06_STL_Usage.md`**
- When to use the STL vs.手写实现
- Container selection guide (vector vs. list vs. deque vs. map)
- Iterator invalidation rules and common pitfalls
- Custom allocator usage and when it is warranted
- Algorithm conventions and naming patterns
- std::variant and std::optional usage

---

## How Agents Should Consume These Skills

### Skill Selection by Task Type

| Task | Primary Skill to Read | Secondary Skills (as needed) |
|------|----------------------|------------------------------|
| Create a new C library | `c/system-prompt.md` → `c/01_Project_Startup.md` | `c/02_Build_System.md`, `c/03_Testing_Framework.md` |
| Create a new C CLI tool | `c/system-prompt.md` → `c/01_Project_Startup.md` | `c/02_Build_System.md` |
| Set up C testing | `c/system-prompt.md` → `c/03_Testing_Framework.md` | `c/01_Project_Startup.md` |
| Debug a C program | `c/system-prompt.md` → `c/04_Debugging_Profile.md` | |
| Optimize a C program | `c/system-prompt.md` → `c/05_Performance_Guide.md` | `c/04_Debugging_Profile.md` |
| Create a new C++ library | `cpp/system-prompt.md` → `cpp/01_Project_Startup.md` | `cpp/02_Build_System.md`, `cpp/03_Testing_Framework.md` |
| Create a new C++ CLI tool | `cpp/system-prompt.md` → `cpp/01_Project_Startup.md` | `cpp/02_Build_System.md` |
| Set up C++ testing | `cpp/system-prompt.md` → `cpp/03_Testing_Framework.md` | `cpp/01_Project_Startup.md` |
| Debug a C++ program | `cpp/system-prompt.md` → `cpp/04_Debugging_Profile.md` | |
| Optimize a C++ program | `cpp/system-prompt.md` → `cpp/05_Performance_Guide.md` | `cpp/04_Debugging_Profile.md`, `cpp/06_STL_Usage.md` |

### Reading Order Within a Skill

When an agent opens a skill file, it should read the document sequentially. The file is structured to build understanding in order:

1. **Purpose statement** — why this file exists and what it covers
2. **Conventions** — rules and standards the agent must follow
3. **Procedures** — step-by-step workflows
4. **Examples** — concrete code and command examples
5. **Validation** — how to confirm the work is correct

Agents should not skip the conventions section even if it seems obvious. The conventions reflect choices specific to this kit that may differ from general practice.

---

## Relationship Between Skill Files

### The Entry Point Pattern

Every skill directory contains a `system-prompt.md` file. This is the **entry point**: the first file an agent reads when beginning a task in that language family.

The `system-prompt.md` file does not repeat all the detail in every other file. Instead, it:

- Orients the agent to the language and toolchain
- Lists all available skills with a one-sentence description of each
- Explains when to read each one
- Provides a high-level map of the development workflow
- Calls out any non-obvious decisions or opinions the kit holds

### Referenced Files

Other skill files are **referenced** from the `system-prompt.md` or from each other when a task requires knowledge from multiple files. References are made using clear language, not implicit links.

Example from `c/system-prompt.md`:

```
For build system setup, see `02_Build_System.md`.
For testing, see `03_Testing_Framework.md`.
```

Agents are expected to follow these references when their task spans multiple concerns.

### No Circular Dependencies

Skill files do not depend on each other in a circular manner. The sequence numbering enforces a partial order: a file with a higher sequence number may reference a file with a lower number, but never the reverse. This ensures agents following references are always moving toward more specific detail, never cycling back.

### C and C++ Are Distinct

The C and C++ skill systems are **separate**. A task in C reads only from `skills/c/`. A task in C++ reads only from `skills/cpp/`. The only exception is when a project explicitly mixes both languages, in which case the agent reads both entry points and resolves conflicts by preferring the language-specific file for each concern.

When conventions conflict between C and C++ skill files, the agent applies the convention from the file matching the language of the current task.

---

## Update Frequency and Versioning

### Living Documents

Skill files are living documents. They are updated when:

- The underlying toolchain changes (new compiler version, new CMake policy)
- A better pattern is discovered and adopted
- A gap is identified and filled
- The kit's conventions evolve based on project experience

### Versioning

Skill files do not use a formal version number in each file. Instead, the entire skill knowledge base is versioned at the directory level:

```
skills/
├── c/
│   └── VERSION — contains the current skill set version string
└── cpp/
    └── VERSION — contains the current skill set version string
```

The version string uses semantic versioning (`MAJOR.MINOR`). When a skill file is changed in a backward-incompatible way (for example, a renamed convention that breaks existing projects), the MAJOR version is incremented. Minor additions (new files, new examples, clarification of existing content) increment the MINOR version.

### Update Notifications

When a skill file is updated, the change is documented in the commit message using the prefix `skill:`:

```
skill(c): clarify Makefile convention for test targets
```

Agents reading git history can use these commit messages to track how the skill knowledge base has evolved.

---

## Quality Bar for Skill Content

Every skill file must meet the following quality standards before it is merged.

### No Placeholder Content

A skill file must not contain:
- Text that says "to be written" or "TBD"
- Sections that exist only as headings with no body
- Boilerplate filler text used to inflate document length
- TODOs that describe what the file should eventually contain

Every skill file must be immediately useful. An agent reading a skill file for guidance must come away with concrete steps it can take.

### Concrete Examples Required

Every procedural section (a step-by-step workflow) must include at least one worked example. The example must show:

- The exact commands to run (with correct syntax)
- The expected output of each command
- How to verify the result of each step

Abstract descriptions of steps without examples are not acceptable.

### Operational Guidance

Skill files describe what to do, not just what exists. For example:

- **Not acceptable:** "The build system supports parallel builds."
- **Acceptable:** "Run `make -j$(nproc)` to compile in parallel using all available CPU cores. Do not use `-j` with no limit on systems with low memory, as concurrent compilation can exhaust RAM."

### Self-Contained

A skill file should be readable without needing to read another file first, except for the entry point. If a skill file references a concept from another file, it must briefly restate the key point so the agent does not have to interrupt its workflow to open a second file.

### Accurate Tool Versions

Skill files specify tool versions where accuracy matters. For example, if a skill file describes CMake behavior that changed in version 3.20, the file states the minimum version required and notes when behavior differs across versions.

---

## How to Add New Skills

### When to Create a New Skill File

A new skill file is warranted when:

1. A recurring task type is not covered by any existing file
2. An existing file grows too large to be maintainable (target: under 300 lines)
3. A distinct workflow requires its own set of conventions that do not fit within an existing file's scope

Do not create a new file simply to break up a long document. First consider whether the content should be restructured within the existing file.

### Process for Adding a New Skill

1. **Propose** — Write a one-paragraph description of the new skill's purpose, scope, and where it fits in the reading sequence (sequence number). Post this as a pull request description for review.

2. **Draft** — Create the file in the appropriate `skills/c/` or `skills/cpp/` directory. Follow the naming convention (`NN_<Descriptive_Title>.md`).

3. **Write** — Fill in the file following the quality bar defined in this document. Ensure at least one worked example.

4. **Reference** — Update `system-prompt.md` in the same directory to include the new file in the skill list with a one-sentence description.

5. **Validate** — Run the agent workflow that this skill is meant to support and confirm that reading the new skill file produces correct, compliant output.

6. **Version bump** — Increment the MINOR version in the `VERSION` file for that language directory.

### Sequence Number Assignment

When adding a new skill, assign a sequence number that reflects its position in the reading order. Use the next available number after the highest existing number in that directory. If the new skill is a prerequisite that should be read earlier, renumber the affected files.

### Removing or Deprecating a Skill

If a skill file becomes obsolete (for example, the tool it covers is no longer supported), mark it as deprecated in its title:

```
02_<Old_Tool>_DEPRECATED.md
```

Do not delete the file. Deprecate it so that agents and other tools that may have cached the path can gracefully handle its absence.

---

## Relationship Between Skill Files: C vs. C++

### Separate Systems

C and C++ have completely separate skill knowledge bases. This is a deliberate design choice because:

- C and C++ have different idioms, conventions, and toolchains
- Agents working in C should not be influenced by C++-specific patterns
- C++ agents should not inherit C conventions that are considered poor practice in C++ (for example, raw pointer arithmetic in contexts where smart pointers are preferred)

### Shared Concepts

Some concepts are relevant to both languages (for example, debugging with GDB, profiling with perf). These are duplicated across both skill systems rather than shared, because the examples and tool invocation patterns differ between C and C++.

When a shared concept is documented in both systems, the examples use the appropriate language. The C example appears in `skills/c/04_Debugging_Profile.md` and the C++ example appears in `skills/cpp/04_Debugging_Profile.md`.

---

## Example: Agent Workflow When Building a New C Library Project

An agent receives the task: "Create a new C library called `libjsonc` that parses JSON. Include a Makefile, a test suite, and documentation in the README."

### Step 1: Read the Entry Point

The agent reads `skills/c/system-prompt.md`.

From this file, the agent learns:
- The kit expects a `src/`, `include/`, `tests/` directory layout
- The primary build system is Makefile for this kit
- Testing conventions are in `03_Testing_Framework.md`
- The agent should read `01_Project_Startup.md` next to begin scaffolding

### Step 2: Scaffold the Project

The agent reads `skills/c/01_Project_Startup.md` and follows the procedure:

1. Creates the directory tree:
   ```
   libjsonc/
   ├── src/
   ├── include/
   │   └── jsonc/
   ├── tests/
   ├── docs/
   ├── Makefile
   └── README.md
   ```

2. Creates the initial `Makefile` using the template in the skill file
3. Creates the first public header file `include/jsonc/jsonc.h`
4. Initializes a git repository and writes `.gitignore` using the kit's conventions

### Step 3: Write the Build System

The agent reads `skills/c/02_Build_System.md` and updates the `Makefile` to follow the kit's conventions:
- Compiler flags: `-Wall -Wextra -Wpedantic -std=c11`
- Build artifact directory: `build/`
- Test target: `make test`
- Clean target: `make clean`

### Step 4: Set Up Testing

The agent reads `skills/c/03_Testing_Framework.md` and:
- Chooses Unity as the test framework (as recommended in the skill file for simple C libraries)
- Creates `tests/test_jsonc.c` with initial tests
- Adds a test runner to the `Makefile`
- Adds coverage reporting with gcov/lcov

### Step 5: Validate

The agent runs:
```bash
make clean && make
make test
```

Both commands succeed. The agent writes the README using the kit's README template and verifies the directory structure matches what the skill files describe.

### Step 6: Consult Debugging and Performance Skills

The agent reads `skills/c/04_Debugging_Profile.md` to understand how to help future developers debug the library, and notes the Valgrind suppressions file location for known toolchain issues.

The workflow completes with a library that adheres to all kit conventions, built via a Makefile that matches the standard targets described in the skill files.

---

## Example: Agent Workflow When Building a New C++ CLI Tool

An agent receives the task: "Build a C++ CLI tool called `cgrep` that searches for patterns in files using regex. Use CMake as the build system and GoogleTest for tests."

### Step 1: Read the Entry Point

The agent reads `skills/cpp/system-prompt.md`.

From this file, the agent learns:
- The kit prefers CMake for C++ projects
- vcpkg is the standard dependency manager
- Smart pointers are required; raw `new`/`delete` is not permitted
- The agent should read `01_Project_Startup.md` to begin

### Step 2: Scaffold the Project

The agent reads `skills/cpp/01_Project_Startup.md` and:

1. Creates the directory tree:
   ```
   cgrep/
   ├── src/
   │   └── main.cpp
   ├── include/
   │   └── cgrep/
   ├── tests/
   ├── cmake/
   ├── CMakeLists.txt
   └── README.md
   ```

2. Creates the initial `CMakeLists.txt` with minimum version 3.20
3. Creates the first source file and public header
4. Initializes git with `.gitignore`

### Step 3: Configure the Build System

The agent reads `skills/cpp/02_Build_System.md` and sets up:
- Target-based build layout
- GoogleTest integration via `find_package`
- Compiler flags: `-Wall -Wextra -Wpedantic -std=c++17`
- Exporting the CMake package for external use

### Step 4: Write the Tests

The agent reads `skills/cpp/03_Testing_Framework.md` and:
- Organizes tests under `tests/` following the kit's naming
- Writes test cases covering regex matching, edge cases, and error conditions
- Adds a `make test` target via CTest
- Configures coverage reporting with LLVM Source Medic

### Step 5: Debugging Preparation

The agent reads `skills/cpp/04_Debugging_Profile.md` and configures:
- CMake debug build types (`-g -O0`)
- AddressSanitizer in the debug build configuration
- Sanitizer-suppressions file for known library issues

### Step 6: Performance Optimization

The agent reads `skills/cpp/05_Performance_Guide.md` and:
- Adds `-O2` optimization to release builds
- Documents the profiling commands in the README for future developers
- Ensures link-time optimization is available via `-flto`

### Step 7: STL Conventions

The agent reads `skills/cpp/06_STL_Usage.md` to ensure STL usage follows kit conventions:
- Uses `std::string_view` where appropriate to avoid unnecessary copies
- Uses `std::optional` for optional return values instead of sentinel values
- Container choices align with the guide (for example, `std::vector` as the default container)

### Step 8: Validate

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build
```

All tests pass. The CLI tool is built and functions as expected.

---

## Summary

The CForge Kit skill knowledge base is an explicit, structured reference that removes ambiguity from agent decisions when building C and C++ projects. By reading the appropriate skill files, an agent can determine:

- What the kit expects in terms of project structure and conventions
- Which tools and frameworks are standard
- How to validate that output meets the kit's quality bar

The knowledge base is organized by language, entry-point-first, and versioned as a whole. It is a living set of documents updated as the kit evolves, with a clear process for extension.