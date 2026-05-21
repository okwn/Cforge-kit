# Embedded Guide — Embedded Systems Constraints and Patterns

## Purpose

This file defines conventions for developing C code in embedded systems contexts. It covers bare-metal constraints, interrupt safety, flash vs RAM considerations, peripheral access, hard real-time requirements, and cross-compilation. Agents must follow these rules when working on embedded C projects.

## Bare-Metal Constraints

### Rule: No dynamic allocation in safety-critical or bare-metal code

```c
/**
 * @file no_malloc.h
 * @brief Memory allocation policy for bare-metal code.
 *
 * This header disables dynamic allocation.
 * Code that includes this header will fail to compile
 * if it uses malloc, calloc, realloc, or free.
 */

#ifndef NO_MALLOC_H
#define NO_MALLOC_H

#define malloc(size)      BUILD_ERROR_no_malloc_allowed
#define calloc(n, size)   BUILD_ERROR_no_malloc_allowed
#define realloc(ptr, sz)  BUILD_ERROR_no_malloc_allowed
#define free(ptr)         BUILD_ERROR_no_malloc_allowed

// Provide alternative: static allocation
// Instead of: T* p = malloc(sizeof(T));
// Use: T p; T* p = &p;  (stack allocation)
// Or: static T p; (BSS allocation)
// Or: T array[SIZE]; (global/static array)

#endif
```

### Static Allocation Patterns

```c
/**
 * Static buffer pool — pre-allocated buffers for dynamic-looking usage.
 */
#define BUFFER_POOL_SIZE 4
#define BUFFER_SIZE 256

typedef struct {
    bool in_use;
    uint8_t data[BUFFER_SIZE];
    size_t length;
} BufferSlot;

static BufferSlot g_buffer_pool[BUFFER_POOL_SIZE];

/**
 * Acquire a buffer from the pool.
 * @return Buffer slot or NULL if none available.
 * @note Caller owns the buffer until release_buffer() is called.
 */
BufferSlot* acquire_buffer(void) {
    for (size_t i = 0; i < BUFFER_POOL_SIZE; i++) {
        if (!g_buffer_pool[i].in_use) {
            g_buffer_pool[i].in_use = true;
            g_buffer_pool[i].length = 0;
            return &g_buffer_pool[i];
        }
    }
    return NULL;  // Pool exhausted
}

/**
 * Release a buffer back to the pool.
 */
void release_buffer(BufferSlot* buf) {
    if (buf == NULL) return;
    buf->in_use = false;
    buf->length = 0;
}
```

### Fixed Stack Size Considerations

```c
/**
 * Stack size estimation.
 *
 * Embedded systems often have limited stack (1KB-16KB).
 * Estimate stack usage by analysis or measurement.
 */

// PROHIBITED: Deep recursion
size_t factorial(size_t n) {
    if (n <= 1) return 1;
    return n * factorial(n - 1);  // Stack grows linearly with n
}

// REQUIRED: Iterative version
size_t factorial_iterative(size_t n) {
    size_t result = 1;
    for (size_t i = 2; i <= n; i++) {
        result *= i;
    }
    return result;
}

// PROHIBITED: Large stack frames
void process_large_data(void) {
    uint8_t buffer[4096];  // 4KB on stack — risky on small stacks
    // ...
}

// REQUIRED: Static or global allocation
static uint8_t g_work_buffer[4096];  // In BSS, not stack
void process_large_data_safe(void) {
    // Uses g_work_buffer instead
}
```

### Watchdog Considerations

```c
/**
 * Watchdog kick pattern.
 *
 * Bare-metal systems often have hardware watchdog timers.
 * Code must periodically "kick" (reset) the watchdog
 * or the system will reset.
 */

/* In startup code or main loop */
void kick_watchdog(void) {
#if defined(HAS_WATCHDOG)
    WATCHDOG->kick = WATCHDOG_KICK_VALUE;
#endif
}

/* In main loop — kick periodically */
void main_loop(void) {
    init_hardware();
    init_application();
    
    while (1) {
        kick_watchdog();  // Reset watchdog timer
        
        process_events();
        update_actuators();
        
        /* Never block for long periods without kicking watchdog */
    }
}

/* For blocking operations, kick before and after */
void longBlockingOperation(void) {
    kick_watchdog();  // Reset before blocking
    for (size_t i = 0; i < 10000; i++) {
        /* Do work in small chunks */
        do_chunk(i);
        kick_watchdog();  // Kick periodically during long operation
    }
}
```

## Interrupt Safety

### Rule: Use `volatile` correctly for hardware registers and shared data

```c
/**
 * Volatile — do not optimize away reads/writes.
 *
 * Use volatile for:
 * 1. Memory-mapped hardware registers
 * 2. Variables shared between main code and ISRs
 * 3. Variables shared between interrupts and tasks
 */

/* GOOD: Volatile hardware register */
volatile uint32_t* const UART0_DR = (volatile uint32_t*)0x4000C000;

/* Read clears interrupt flag — compiler must read */
if (UART0_STATUS->irq_pending) {
    UART0_STATUS->irq_pending = 1;  // Write clears flag
    handle_uart_irq();
}

/* GOOD: Shared variable between ISR and main */
volatile bool g_data_ready = false;

ISR(uart0_irq) {
    g_data_ready = true;  // ISR sets, main reads
}

int main(void) {
    while (1) {
        if (g_data_ready) {
            g_data_ready = false;  // Main clears
            process_data();
        }
    }
}
```

### Critical Section Patterns

```c
/**
 * Critical section — disable interrupts to protect shared data.
 *
 * Use when data is shared between ISR and main code,
 * and the data size fits in a basic type.
 */

/* Method 1: Global interrupt disable (Cortex-M example) */
void critical_section_enter(void) {
    __disable_irq();  // Disable all interrupts
    /* Store previous state if nested */
}

void critical_section_exit(void) {
    __enable_irq();  /* Restore previous state if nested */
}

/* Method 2: Specific interrupt mask (if only one IRQ matters) */
void critical_section_enter_isr(uint32_t irq_mask) {
    irq_mask = UART0->IER;  // Save current interrupt enable
    UART0->IER = 0;         // Disable UART interrupts
}

void critical_section_exit_isr(uint32_t irq_mask) {
    UART0->IER = irq_mask;  // Restore
}

/* Method 3: Atomic operations for simple data */
#include <stdatomic.h>

atomic_int g_counter = ATOMIC_VAR_INIT(0);

void increment_counter(void) {
    atomic_fetch_add(&g_counter, 1);  // Atomic, no critical section needed
}
```

### Memory Barriers

```c
/**
 * Memory barriers — ensure memory ordering.
 *
 * On reorder-capable CPUs (ARM, etc.), loads and stores may be reordered.
 * Memory barriers ensure operations complete in program order.
 */

#include <stdatomic.h>

/* Compiler barrier — prevents compiler reordering, not CPU reordering */
#define COMPILER_BARRIER() asm volatile("" ::: "memory")

/* Full memory barrier — both compiler and CPU */
#define MEMORY_BARRIER() asm volatile("dmb sy" ::: "memory")

/* Use after writing to hardware register */
void write_to_hw_reg(uint32_t reg_addr, uint32_t value) {
    volatile uint32_t* reg = (volatile uint32_t*)reg_addr;
    *reg = value;
    MEMORY_BARRIER();  // Ensure write completes before continuing
}

/* Use before reading shared data after interrupt */
volatile bool g_flag = false;
volatile int g_data = 0;

void isr_handler(void) {
    g_data = compute_value();
    MEMORY_BARRIER();  // Ensure data write completes before flag
    g_flag = true;
}

int main(void) {
    while (!g_flag) { /* spin */ }
    MEMORY_BARRIER();  // Ensure flag read sees data write
    process(g_data);
}
```

### Interrupt Re-entrancy

```c
/**
 * ISR guidelines:
 *
 * 1. ISRs should be as short as possible
 * 2. No blocking operations (no malloc, no sem_wait in blocking mode)
 * 3. Only use re-entrant, async-signal-safe functions
 * 4. Communicate with main code via volatile variables or FIFOs
 */

/* PROHIBITED: Long ISR */
void timer_irq_handler(void) {
    /* BAD: Doing too much in ISR */
    for (size_t i = 0; i < 1000; i++) {
        process_item(i);  /* May be slow */
    }
    uart_send("done");    /* May block */
}

/* GOOD: ISR sets flag, main does work */
volatile bool g_timer_event = false;

void timer_irq_handler(void) {
    TIMER->INTCLR = 1;  // Clear interrupt flag
    g_timer_event = true;  // Signal main
}

int main(void) {
    init_timer();
    enable_interrupts();
    
    while (1) {
        if (g_timer_event) {
            g_timer_event = false;
            process_items();  // Done in main context
        }
    }
}
```

## Flash vs RAM Constraints

### Rule: `const` data goes in flash; mutable data in RAM

```c
/**
 * @file flash_layout.h
 * @brief Flash/RAM memory organization.
 *
 * On embedded systems:
 * - Code and const data → Flash (non-volatile, limited writes)
 * - Mutable global/state → RAM (volatile, unlimited writes)
 * - Stack → RAM
 */

/* const data goes in flash (/.rodata section) */
const char FIRMWARE_VERSION[] = "1.2.3";
const float CALIBRATION_TABLE[] = { 1.0, 1.5, 2.0, 2.5 };

/* Use const for lookup tables, strings, calibration data */
const uint8_t CRC_TABLE[256] = {
    0x00, 0x07, 0x0e, 0x09, ...
};

/* Functions in flash — always const */
const char* get_version_string(void) {
    return FIRMWARE_VERSION;  // Returns pointer to flash
}

/* Mutable state in RAM */
static volatile uint32_t g_tick_count = 0;
static State g_current_state = STATE_INIT;

/* Stack — automatic, in RAM */
void process_data(const uint8_t* input, size_t len) {
    uint8_t buffer[64];  // In RAM
    // ...
}
```

### Flash Wear Leveling

```c
/**
 * Flash writing constraints.
 *
 * Flash has limited write cycles (10K-100K typical).
 * Wear leveling spreads writes across sectors.
 */

/* BAD: Writing to flash frequently */
void log_value(uint32_t value) {
    /* DON'T: Write to flash on every log */
    volatile uint32_t* flash_addr = (volatile uint32_t*)LOG_FLASH_ADDR;
    *flash_addr = value;  // Flash wear!
}

/* GOOD: Buffer in RAM, write to flash periodically */
static uint32_t g_log_buffer[LOG_BUFFER_SIZE];
static size_t g_log_count = 0;

void log_value_ram(uint32_t value) {
    if (g_log_count < LOG_BUFFER_SIZE) {
        g_log_buffer[g_log_count++] = value;  // RAM, unlimited writes
    }
}

void flush_log_to_flash(void) {
    /* Called periodically or before sleep */
    for (size_t i = 0; i < g_log_count; i++) {
        write_flash(LOG_FLASH_ADDR + i * 4, g_log_buffer[i]);
    }
    g_log_count = 0;
}
```

### Startup Code

```c
/**
 * @file startup.c
 * @brief Minimal startup code for embedded systems.
 *
 * Responsibilities:
 * 1. Copy .data from flash to RAM (initialized globals)
 * 2. Zero .bss (uninitialized globals)
 * 3. Set up stack pointer
 * 4. Call constructors (C++)
 * 5. Jump to main
 */

/* These symbols are defined by the linker */
extern uint32_t _etext;   /* End of flash-loaded data */
extern uint32_t _sdata;  /* Start of .data in RAM */
extern uint32_t _edata;  /* End of .data in RAM */
extern uint32_t _sbss;   /* Start of .bss */
extern uint32_t _ebss;   /* End of .bss */

void _start(void) {
    /* Copy .data section (initialized globals) */
    uint32_t* src = &_etext;
    uint32_t* dest = &_sdata;
    while (dest < &_edata) {
        *dest++ = *src++;
    }
    
    /* Zero .bss section (uninitialized globals) */
    dest = &_sbss;
    while (dest < &_ebss) {
        *dest++ = 0;
    }
    
    /* Set up stack pointer */
    extern uint32_t _estack;  /* End of stack, from linker script */
    __asm__ volatile ("mov sp, %0" :: "r" (&_estack));
    
    /* Call C++ constructors if needed */
    extern void (*__init_array_start[])(void);
    extern void (*__init_array_end[])(void);
    for (void (**p)(void) = __init_array_start; p < __init_array_end; ++p) {
        (*p)();
    }
    
    /* Call main */
    extern int main(void);
    main();
    
    /* If main returns, halt */
    while (1) { }
}
```

## Peripheral Access (MMIO)

### Register Definition Patterns

```c
/**
 * @file stm32_uart.h
 * @brief Memory-mapped peripheral register definitions.
 *
 * Registers are accessed via volatile pointers.
 * Bitfields provide convenient access to individual fields.
 */

/* Base address from datasheet */
#define UART1_BASE ((uint32_t)0x40011000)

typedef struct {
    volatile uint32_t SR;   /* Status register */
    volatile uint32_t DR;   /* Data register */
    volatile uint32_t BRR;  /* Baud rate register */
    volatile uint32_t CR1;  /* Control register 1 */
    volatile uint32_t CR2;  /* Control register 2 */
    volatile uint32_t CR3;  /* Control register 3 */
    volatile uint32_t GTPR; /* Guard time and prescaler */
} UART_TypeDef;

#define UART1 ((UART_TypeDef*)UART1_BASE)

/* Bit definitions for SR */
#define UART_SR_PE    (1 << 0)   /* Parity error */
#define UART_SR_FE    (1 << 1)   /* Framing error */
#define UART_SR_NE    (1 << 2)   /* Noise error */
#define UART_SR_ORE   (1 << 3)   /* Overrun error */
#define UART_SR_RXNE  (1 << 5)   /* Read data register not empty */
#define UART_SR_TC    (1 << 6)   /* Transmission complete */
#define UART_SR_TXE   (1 << 7)   /* Transmit data register empty */

/* Bitfield access */
typedef union {
    uint32_t value;
    struct {
        uint32_t PE    : 1;  /* Parity error enable */
        uint32_t PCE   : 1;  /* Parity control enable */
        uint32_t PS    : 1;  /* Parity selection */
        uint32_t TE    : 1;  /* Transmitter enable */
        uint32_t RE    : 1;  /* Receiver enable */
        uint32_t       : 1;
        uint32_t RXNEIE: 1;  /* RXNE interrupt enable */
        uint32_t TCIE  : 1;  /* Transmission complete interrupt enable */
        uint32_t TXEIE : 1;  /* TXE interrupt enable */
        uint32_t       : 24;
    } bits;
} CR1_bits;

_Static_assert(sizeof(CR1_bits) == sizeof(uint32_t), "CR1_bits must be 32 bits");

/* Safe register access */
uint32_t uart_read_sr(UART_TypeDef* uart) {
    return uart->SR;  /* Volatile read */
}

void uart_write_cr1(UART_TypeDef* uart, uint32_t value) {
    uart->CR1 = value;  /* Volatile write */
    (void)uart;  /* Prevent unused warning */
}
```

### Bitband Access (Cortex-M)

```c
/**
 * Bitband alias — access single bits as memory locations.
 *
 * On Cortex-M, each bit in a peripheral has its own address.
 * Bitband alias: 0x42000000 + (addr - 0x40000000) * 32 + bit * 4
 */

/* Calculate bitband alias address */
#define BITBAND_PERIPH(addr, bit) \
    ((volatile uint32_t*)(0x42000000 + \
        (((uint32_t)(addr) - 0x40000000) * 32) + \
        ((bit) * 4)))

/* Example: Set UART TXE interrupt enable without read-modify-write */
#define UART1_CR1_TXEIE (*BITBAND_PERIPH(&UART1->CR1, 7))

void enable_tx_interrupt(void) {
    UART1_CR1_TXEIE = 1;  /* Atomic bit set */
}

void disable_tx_interrupt(void) {
    UART1_CR1_TXEIE = 0;  /* Atomic bit clear */
}
```

## Hard Real-Time Constraints

### Rule: Deterministic allocation, no heap in real-time paths

```c
/**
 * Real-time constraints:
 *
 * 1. No malloc/free in critical paths (non-deterministic)
 * 2. No cache-unfriendly memory patterns
 * 3. No blocking operations in ISR context
 * 4. Fixed-priority scheduling analysis
 */

/* PROHIBITED in real-time code */
void rt_task(void) {
    uint8_t* buf = malloc(256);  /* Non-deterministic latency */
    /* ... */
    free(buf);
}

/* REQUIRED: Pre-allocated buffers */
static uint8_t g_rt_task_buffer[256];  /* Static allocation */
static bool g_rt_buffer_used = false;

uint8_t* acquire_rt_buffer(void) {
    /* This must have bounded worst-case time */
    g_rt_buffer_used = true;
    return g_rt_task_buffer;
}

void release_rt_buffer(void) {
    g_rt_buffer_used = false;
}
```

### Priority Inheritance

```c
/**
 * Mutex with priority inheritance for real-time systems.
 *
 * Without priority inheritance, priority inversion can cause
 * missed deadlines.
 */

/* CMSIS-RTOS2 mutex with priority inheritance */
#include <cmsis_os2.h>

osMutexId_t rt_mutex;

void init_mutex(void) {
    osMutexAttr_t attr = {
        .name = "RT_Mutex",
        .attr_bits = osMutexPInherit,  /* Priority inheritance */
    };
    rt_mutex = osMutexNew(&attr);
}

void rt_task_low(void) {
    osMutexAcquire(rt_mutex, osWaitForever);
    /* Low-priority task holds mutex */
    osMutexRelease(rt_mutex);
}

void rt_task_high(void) {
    /* If high-priority task blocked by low-priority holder,
       the holder's priority is temporarily boosted */
    osMutexAcquire(rt_mutex, osWaitForever);
    /* Critical section */
    osMutexRelease(rt_mutex);
}
```

## Cross-Compilation Setup

### Toolchain Detection

```bash
# Detect ARM GCC toolchain
TARGET=arm-none-eabi
CC=${TARGET}-gcc
CFLAGS="--target=${TARGET} -mcpu=cortex-m4 -mthumb -Wall"

# Verify toolchain
${CC} --version
# arm-none-eabi-gcc (Arm GNU Toolchain 13.3) ...

# Test compilation
echo 'int main(){return 0;}' | ${CC} -xc - -o /tmp/test.elf
echo $?  # Should be 0
```

### CMake Cross-Compilation

```cmake
# cmake/arm-none-eabi.cmake
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR ARM)

# Toolchain location
set(TOOLCHAIN_ROOT /opt/arm-none-eabi)
set(CMAKE_C_COMPILER ${TOOLCHAIN_ROOT}/bin/arm-none-eabi-gcc)
set(CMAKE_CXX_COMPILER ${TOOLCHAIN_ROOT}/bin/arm-none-eabi-g++)
set(CMAKE_ASM_COMPILER ${TOOLCHAIN_ROOT}/bin/arm-none-eabi-gcc)
set(CMAKE_OBJCOPY ${TOOLCHAIN_ROOT}/bin/arm-none-eabi-objcopy)
set(CMAKE_SIZE ${TOOLCHAIN_ROOT}/bin/arm-none-eabi-size)

# Target flags
set(CMAKE_C_FLAGS_INIT "--target=arm-none-eabi -mcpu=cortex-m4 -mthumb -Wall -Wextra")
set(CMAKE_EXE_LINKER_FLAGS_INIT "-T ${CMAKE_SOURCE_DIR}/linker.ld -mthumb -specs=nano.specs -lc")

# No search paths for hardware
set(CMAKE_FIND_ROOT_PATH /opt/arm-none-eabi/${CMAKE_SYSTEM_NAME})
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE偶像 ONLY)
```

### Linker Script Basics

```ld
/* linker.ld — basic ARM Cortex-M linker script */

ENTRY(_start)

/* Flash: starts at 0x08000000 */
FLASH (rx) : ORIGIN = 0x08000000, LENGTH = 256K

/* RAM: starts at 0x20000000 */
RAM (rwx) : ORIGIN = 0x20000000, LENGTH = 64K

/* Stack size */
_stack_size = 0x400;  /* 1KB stack */

/* Output sections */
SECTIONS {
    .text : {
        . = ALIGN(4);
        _start = .;
        KEEP(*(.isr_vector))  /* Interrupt vectors */
        *(.text*)             /* Code */
        *(.rodata*)            /* const data in flash */
        . = ALIGN(4);
        _etext = .;
    } > FLASH

    .data : {
        _sdata = .;
        *(.data*)              /* Initialized data */
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    _sidata = LOADADDR(.data);

    .bss : {
        _sbss = .;
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    /DISCARD/ : {
        *(.ARM.exidx*)   /* Discard ARM exception index */
    }

    .stack : {
        . = ALIGN(8);
        . = . + _stack_size;
        . = ALIGN(8);
        _estack = .;
    } > RAM
}
```

## Checklist

- [ ] No malloc/calloc/realloc/free in safety-critical code
- [ ] Static allocation used for buffers and data structures
- [ ] Stack usage estimated and within limits
- [ ] Watchdog periodically kicked in main loop
- [ ] Volatile used for hardware registers and ISR-shared variables
- [ ] Critical sections disable interrupts correctly
- [ ] Memory barriers used where required by hardware
- [ ] ISRs are short and do not block
- [ ] const data placed in flash (/.rodata)
- [ ] Flash write wear considered
- [ ] MMIO registers defined with volatile
- [ ] Bitfields verified to not exceed register width
- [ ] Real-time paths use only deterministic operations
- [ ] Cross-compiler toolchain verified working
- [ ] Linker script correctly places sections in memory

## Example Prompt Snippets

**Creating embedded project structure:**
```
Create a bare-metal ARM Cortex-M4 project at /projects/firmware/
- No dynamic allocation (static buffers only)
- Volatile hardware register definitions
- Interrupt handler with critical section
- Watchdog kick in main loop
- Static memory layout in linker script
- Cross-compile with arm-none-eabi-gcc
- Produce .elf and .bin files
```

**Adding flash wear leveling:**
```
Add wear-leveling flash logger to /projects/firmware/
- Buffer in RAM, flush periodically
- Minimum flash write interval enforced
- Sector rotation across 4 sectors
- Report when approaching write limit
```

**Porting to new MCU:**
```
Port the peripheral driver from STM32 to nRF52840 at /projects/firmware/
- Convert register definitions to nRF52 format
- Update linker script for nRF52 memory map
- Test GPIO, UART, and timer peripherals
- Verify with cross-compiler
```
