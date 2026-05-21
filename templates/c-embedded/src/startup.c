/*
 * startup.c - Minimal startup code for bare-metal embedded
 *
 * This file provides the minimal startup sequence required for:
 * 1. Setting up the stack pointer
 * 2. Initializing .bss to zero
 * 3. Calling main()
 *
 * For actual hardware, this would be target-specific.
 * This template targets QEMU-hosted ARM emulation.
 */

/* Define these symbols so the linker knows about memory layout */
extern unsigned long _estack;   /* End of stack (from linker script) */
extern unsigned long _sidata;   /* Start of .data in flash */
extern unsigned long _sdata;    /* Start of .data in RAM */
extern unsigned long _edata;    /* End of .data */
extern unsigned long _sbss;     /* Start of .bss */
extern unsigned long _ebss;     /* End of .bss */

/*
 * Minimal delay function (no timer hardware assumed)
 * Uses a simple loop to waste cycles.
 */
static void minimal_delay(volatile unsigned long count)
{
    while (count--) {
        __asm__ volatile ("nop");
    }
}

/*
 * Copy .data section from flash to RAM
 *
 * This is needed because .data is stored in non-volatile memory (flash)
 * but needs to be in RAM for modification.
 */
static void copy_data_section(void)
{
    unsigned long *src = &_sidata;
    unsigned long *dest = &_sdata;

    while (dest < &_edata) {
        *dest++ = *src++;
    }
}

/*
 * Zero out the .bss section
 *
 * C standard requires all global/static variables to be zero-initialized
 * if not explicitly set. The linker places them in .bss, which we zero here.
 */
static void zero_bss_section(void)
{
    unsigned long *dest = &_sbss;

    while (dest < &_ebss) {
        *dest++ = 0;
    }
}

/*
 * Weak default interrupt handler
 * Can be overridden by defining a function with the same name
 */
__attribute__((weak)) void Default_Handler(void)
{
    while (1) {
        /* Hang in infinite loop on unexpected interrupt */
    }
}

/*
 * Stack pointer initialization alias
 * GCC/Clang use different syntax for the initial stack pointer
 */
__attribute__((used)) static void init_stack_pointer(void)
{
    __asm__ volatile ("ldr sp, =_estack");
}

/*
 * Main startup function
 *
 * This is called from the reset vector before main().
 * On real hardware, this would be in the vector table.
 */
void Reset_Handler(void)
{
    /* Copy .data from flash to RAM */
    copy_data_section();

    /* Zero .bss */
    zero_bss_section();

    /* Call static constructors (not used in freestanding, but kept for compatibility) */
    /* _init(); */

    /* Call the application's main function */
    main();

    /* If main returns, halt (should never happen on bare metal) */
    while (1) {
        minimal_delay(1000);
    }
}

/*
 * Default exception handlers
 * These can be overridden by defining the actual handler functions.
 */
void Default_Reset_Handler(void)
{
    Reset_Handler();
}

/*
 * Minimal vector table for QEMU ARM
 * In a real embedded system, this would be much larger and target-specific.
 */
typedef void (*vector_entry_t)(void);

__attribute__((section(".isr_vector"))) vector_entry_t vector_table[] = {
    (vector_entry_t)(&_estack),    /* 0: Initial Stack Pointer */
    Reset_Handler,                  /* 1: Reset */
    Default_Handler,                 /* 2: NMI Handler */
    Default_Handler,                 /* 3: Hard Fault Handler */
    Default_Handler,                 /* 4: Memory Management Fault */
    Default_Handler,                 /* 5: Bus Fault */
    Default_Handler,                 /* 6: Usage Fault */
    Default_Handler,                 /* 7: Reserved */
    Default_Handler,                 /* 8: Reserved */
    Default_Handler,                 /* 9: Reserved */
    Default_Handler,                 /* 10: Reserved */
    Default_Handler,                 /* 11: SVCall */
    Default_Handler,                 /* 12: Debug Monitor */
    Default_Handler,                 /* 13: Reserved */
    Default_Handler,                 /* 14: PendSV */
    Default_Handler,                 /* 15: SysTick */
    /* Peripheral interrupts would follow here */
};