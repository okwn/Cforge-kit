# c_embedded - Bare-Metal Embedded C Template

A minimal C17 embedded project template designed for bare-metal targets (QEMU-hosted ARM). This template demonstrates proper embedded patterns including no-heap operation, MMIO access, watchdog concepts, and interrupt handling.

## Key Features

- **No Heap**: Zero dynamic memory allocation - all memory is statically allocated
- **No Standard Library**: Uses `-nostdlib` and `-ffreestanding` for bare-metal operation
- **Cross-Compilation Ready**: ARM Cortex-A9 support (QEMU vexpress-a9 target)
- **Host-Based Testing**: Unit tests can run on development machine
- **C17 Standard**: Modern C with optional C23 support

## Embedded Constraints

### No Heap Policy

This template enforces a no-heap policy to ensure predictable memory usage:

```c
/* All memory is statically allocated: */
static volatile uint32_t g_led_state = 0;

/* Arrays must have fixed size: */
#define UART_BUFFER_SIZE 64
static char uart_rx_buffer[UART_BUFFER_SIZE];

/* No malloc(), calloc(), realloc(), or free() are used */
```

If you need dynamic allocation in embedded systems, consider:
1. Static memory pools (pre-allocated blocks)
2. Stack-based allocation (fixed-size local arrays)
3. Arena allocators (pre-allocated memory regions)

### No Standard Library

The code does not depend on:
- `stdio.h` (no printf, scanf)
- `stdlib.h` (no malloc, exit)
- `string.h` (no strcpy, strcat - we use safe alternatives)

## Building

### Host-Based Build (for testing)

```bash
# Debug build (runs host tests)
cmake --preset debug
cmake --build --preset debug

# Release build
cmake --preset release
cmake --build --preset release

# Run host tests
./build/debug/c_embedded_host_tests
```

### Cross-Compilation (ARM)

Requires ARM cross-compiler toolchain:

```bash
# Install ARM toolchain (Debian/Ubuntu)
sudo apt-get install gcc-arm-none-eabi gdb-arm-none-eabi

# Cross-compile
cmake --preset cross-compile
cmake --build --preset cross-compile

# Results in build/arm/c_embedded.elf
```

### Using Shell Scripts

```bash
# Build
./scripts/build.sh

# Test (runs host-based tests)
./scripts/test.sh
```

## Running on QEMU

Once built, you can run on QEMU:

```bash
# Install QEMU with ARM support
sudo apt-get install qemu-system-arm

# Run on QEMU vexpress-a9 machine
qemu-arm -M vexpress-a9 \
    -kernel build/debug/c_embedded.elf \
    -nographic \
    -serial null \
    -serial mon:stdio
```

Note: This is a template - the blinky code may not work on all QEMU configurations. Adjust peripheral base addresses in `main.c` as needed.

## Project Structure

```
c_embedded/
├── CMakeLists.txt           # Build configuration
├── CMakePresets.json        # Build presets
├── src/
│   ├── startup.c           # Minimal startup, vector table
│   ├── main.c              # Application code (blinky example)
│   └── linker.ld           # ARM linker script
├── include/
│   └── embedded/
│       ├── hardware.h      # MMIO access patterns
│       └── assert.h        # Lightweight assert
├── tests/
│   └── test_hardware.c     # Host-based unit tests
├── scripts/
│   ├── build.sh            # Build script
│   └── test.sh            # Test script
├── .clang-format
├── .clang-tidy
└── .gitignore
```

## Hardware Patterns

### MMIO Register Access

```c
/* Define peripheral structure (memory-mapped) */
typedef struct {
    volatile uint32_t DATA;
    volatile uint32_t DIR;
    volatile uint32_t IS;
    /* ... */
} gpio_regs_t;

#define GPIO0_BASE ((uintptr_t)0x1001C000)
#define GPIO0 ((gpio_regs_t *)GPIO0_BASE)

/* Access registers */
uint32_t val = hw_read32(&GPIO0->DATA);
hw_write32(&GPIO0->DIR, 0xFF);
hw_modify32(&GPIO0->DATA, 0x0F, 0x05);
```

### Bit Manipulation

```c
/* Set bits */
reg = hw_set_bits(reg, BIT(5));

/* Clear bits */
reg = hw_clear_bits(reg, BIT(5));

/* Extract field */
uint32_t field = hw_extract_field(reg, 8, 4);

/* Insert field */
reg = hw_insert_field(reg, value, 8, 4);
```

### Watchdog Timer Pattern

```c
void watchdog_init(uint32_t timeout_ms, int enable_reset);
void watchdog_feed(void);
uint32_t watchdog_get_time_remaining_ms(void);
```

### Interrupt Handler Pattern

```c
volatile uint32_t g_timer_ticks = 0;

void timer_interrupt_handler(void)
{
    g_timer_ticks++;
    /* Acknowledge interrupt */
}

void enable_interrupts(void)
{
    __asm__ volatile ("cpsie i");
}
```

## Testing

### Host-Based Tests

Unit tests run on the development machine:

```bash
# Build and run
cmake --preset debug
cmake --build --preset debug
./build/debug/c_embedded_host_tests
```

### On-Target Testing

For actual hardware or QEMU:
1. Load the ELF file
2. Set breakpoints
3. Inspect registers and memory

## Extending the Template

### Adding New Hardware Peripherals

1. Define register structure in a header file
2. Add base address constants
3. Create accessor functions
4. Add unit tests (host-based if possible)

### Adding Interrupt Handlers

1. Add handler function to vector table in `startup.c`
2. Implement the handler in a source file
3. Enable interrupt in NVIC (ARM) or equivalent

### Adding More Code

```c
/* New source file: src/uart.c */
#include "embedded/hardware.h"

/* Your implementation */
```

Then add to `CMakeLists.txt`:
```cmake
target_sources(${PROJECT_NAME} PRIVATE
    src/startup.c
    src/main.c
    src/uart.c  # Add new file here
)
```

## Dependencies

### Host Development

- CMake 3.21+
- C compiler (GCC or Clang)
- For testing: standard C library

### Cross-Compilation (ARM)

- arm-none-eabi-gcc
- arm-none-eabi-gdb
- arm-none-eabi-newlib (for libraries)

### QEMU (Optional)

- qemu-system-arm

## Disclaimer

This is a **template for learning and development**. The code:
- Makes assumptions about hardware addresses that may not match your hardware
- Uses simplified implementations not suitable for production
- Has not been tested on actual hardware

Before using in production:
1. Verify all peripheral addresses for your hardware
2. Add proper error handling
3. Add comprehensive hardware validation
4. Perform thorough testing on target hardware