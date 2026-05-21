# Playbook: Embedded C Project

## Context
Setting up a new C project for embedded systems with strict constraints.

## Assumptions
- Resource-constrained target (MCU, bare-metal)
- No dynamic memory allocation (or minimal)
- No exceptions, no RTTI
- Single-threaded or minimal threading
- Cross-compilation toolchain (ARM Cortex-M, RISC-V, etc.)

## Steps

### 1. Choose Stack
Use `cfk recommend --language c --project-type embedded --embedded --constraints noDynamicAllocation`:
- Standard: C11 (static memory, no heap)
- Build: CMake with toolchain file
- Deps: None or minimal (vendor)
- Tests: Unity (minimal, no heap)
- Static analysis: clang-tidy (c-safe)

### 2. Toolchain File (cmake/arm-none-eabi.cmake)
```cmake
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

# Cross compiler
set(CMAKE_C_COMPILER arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER arm-none-eabi-g++)
set(CMAKE_ASM_COMPILER arm-none-eabi-gcc)

# Target architecture
set(TARGET_MCPU cortex-m4)
set(TARGET_FPU fpv4-sp-d16)
set(TARGET_ARCH -march=armv7e-m)

# No sysroot (bare metal)
set(CMAKE_SYSROOT "")

# Skip compiler tests (no host linking)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)

# Flags
set(CMAKE_C_FLAGS_INIT "-mthumb -mabi=aapcs -std=c11 -Wall -Wextra")
set(CMAKE_CXX_FLAGS_INIT "-mthumb -mabi=aapcs -std=c11 -fno-exceptions -fno-rtti")
```

### 3. CMakeLists.txt for Embedded
```cmake
cmake_minimum_required(VERSION 3.21)
project(myembedded LANGUAGES C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# No exceptions, no RTTI, minimal runtime
add_compile_options(
    -fno-exceptions
    -fno-rtti
    -ffunction-sections
    -fdata-sections
)

# Linker flags
set(CMAKE_EXE_LINKER_FLAGS "-T linker.ld -Wl,--gc-sections")

# Optimization
set(CMAKE_BUILD_TYPE Release)
set(CMAKE_C_FLAGS_RELEASE "-Os")

add_executable(myfirmware.elf
    src/startup.c
    src/main.c
    src/system.c
)

# Generate binary
add_custom_command(TARGET myfirmware.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary myfirmware.elf myfirmware.bin
    COMMENT "Generating binary"
)
```

### 4. Linker Script (linker.ld)
```ld
ENTRY(_start)

MEMORY
{
    FLASH (rx)  : ORIGIN = 0x08000000, LENGTH = 256K
    RAM (rwx)    : ORIGIN = 0x20000000, LENGTH = 64K
}

SECTIONS
{
    .text :
    {
        . = ALIGN(4);
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    .data :
    {
        . = ALIGN(4);
        *(.data*)
        . = ALIGN(4);
    } > RAM AT > FLASH

    .bss :
    {
        . = ALIGN(4);
        *(.bss*)
        . = ALIGN(4);
    } > RAM
}
```

### 5. Startup Code (src/startup.c)
```c
extern unsigned long _etext;
extern unsigned long _sdata;
extern unsigned long _edata;
extern unsigned long _sbss;
extern unsigned long _ebss;

__attribute__((naked, noreturn))
void _reset(void) {
    // Copy .data from flash to ram
    unsigned long* src = &_etext;
    unsigned long* dest = &_sdata;
    while (dest < &_edata) *dest++ = *src++;

    // Zero .bss
    unsigned long* bss = &_sbss;
    while (bss < &_ebss) *bss++ = 0;

    // Call static constructors
    // __libc_init_array();

    // Jump to main
    main();

    // If main returns, loop forever
    for (;;);
}

void default_handler(void) { for (;;); }
void nmi_handler(void) __attribute__((weak, alias("default_handler")));

__attribute__((section(".isr_vector")))
void (* const vectors[])(void) = {
    (void(*)(void))((unsigned long)&_ebss + 4),  // Initial SP
    _reset,
    nmi_handler,
    // ... other handlers
};
```

### 6. Memory-Safe Static Allocation
```c
#include <stdint.h>

// Static allocation only - no malloc
static uint8_t buffer[256];
static int buffer_index = 0;

// For fixed-size pools
#define POOL_COUNT 16
#define POOL_ITEM_SIZE 32

typedef struct {
    uint8_t data[POOL_ITEM_SIZE];
    uint8_t in_use;
} pool_item_t;

static pool_item_t pool[POOL_COUNT];

pool_item_t* pool_alloc(void) {
    for (int i = 0; i < POOL_COUNT; i++) {
        if (!pool[i].in_use) {
            pool[i].in_use = 1;
            return &pool[i];
        }
    }
    return NULL;  // Pool exhausted
}

void pool_free(pool_item_t* item) {
    item->in_use = 0;
}
```

### 7. Unity Test Framework (for host testing)
```cmake
include(FetchContent)
FetchContent_Declare(
    unity
    GIT_REPOSITORY https://github.com/ThrowTheSwitch/Unity.git
    GIT_TAG v2.5.2
)
FetchContent_MakeAvailable(unity)

add_executable(test_runner
    tests/test_main.c
    src/core.c
    src/utils.c
)
target_link_libraries(test_runner PRIVATE Unity)
```

### 8. Cross-Platform Build
```bash
# Configure for ARM target
cmake -B build -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake

# Build
cmake --build build

# Generate bin/hex
arm-none-eabi-objcopy -O binary build/myembedded.elf myembedded.bin
arm-none-eabi-objcopy -O ihex build/myembedded.elf myembedded.hex
```

### 9. CI for Embedded
```yaml
jobs:
  cross-compile:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Install toolchain
        run: sudo apt install gcc-arm-none-eabi
      - name: Configure
        run: cmake -B build -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
      - name: Build
        run: cmake --build build
      - name: Size check
        run: arm-none-eabi-size build/myfirmware.elf
        # Warn if .text > 256K or .data + .bss > 64K

  host-tests:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - name: Host test
        run: |
          cmake -B build-host -DCMAKE_BUILD_TYPE=Debug
          cmake --build build-host
          ctest --preset=debug
```

## Embedded Checklist
- [ ] Toolchain file correct for target
- [ ] No dynamic allocation (static buffers only)
- [ ] No exceptions, no RTTI flags set
- [ ] Linker script matches device memory layout
- [ ] Startup code copies .data, zeros .bss
- [ ] ISR vector table correct for device
- [ ] Optimization level appropriate (-Os)
- [ ] Size analysis passes (FLASH, RAM limits)
- [ ] Host-side unit tests pass
- [ ] Cross-compile produces valid ELF