/*
 * linker.ld - Linker script for ARM embedded (QEMU vexpress-a9)
 *
 * Memory layout for QEMU vexpress-a9:
 * - Flash/ROM: 0x00000000 - 0x00100000 (1 MB)
 * - SRAM: 0x00100000 - 0x00200000 (1 MB)
 * - Peripherals: 0x10000000 - 0x20000000
 *
 * This is a simplified linker script for QEMU-hosted development.
 * Real hardware would have different memory layout.
 */

MEMORY
{
    /*
     * ROM: where code and read-only data go
     * On QEMU vexpress-a9, this is NOR flash
     */
    ROM (rx) : ORIGIN = 0x00000000, LENGTH = 1M

    /*
     * RAM: where .data and .bss go, and where the stack/heap would be
     */
    RAM (rwx) : ORIGIN = 0x00100000, LENGTH = 1M
}

/*
 * Stack configuration
 */
_stack_size = 4096;  /* 4 KB stack */

/*
 * Heap configuration (disabled in this no-heap template)
 * Setting to 0 ensures no heap allocation via sbrk()
 */
_heap_size = 0;

/*
 * Output sections
 */
SECTIONS
{
    /*
     * .isr_vector section - interrupt vector table
     * Must be at the start of ROM
     */
    .isr_vector 0x00000000 :
    {
        . = ALIGN(4);
        _start_vector = .;
        KEEP(*(.isr_vector))
        . = ALIGN(4);
    } > ROM

    /*
     * .text section - code
     */
    .text :
    {
        . = ALIGN(4);
        *(.text)
        *(.text.*)
        *(.rodata)
        *(.rodata.*)
        . = ALIGN(4);
        _etext = .;
    } > ROM

    /*
     * .data section - initialized data (copied from flash to RAM)
     */
    .data : AT (_etext)
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data.*)
        . = ALIGN(4);
        _edata = .;
    } > RAM

    /*
     * .bss section - zero-initialized data
     */
    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        *(.bss)
        *(.bss.*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
    } > RAM

    /*
     * _end marker (used by newlib/libc for sbrk)
     * This marks the end of used RAM
     */
    _end = .;

    /*
     * Stack at the end of RAM
     */
    .stack :
    {
        . = ALIGN(8);
        _estack = . + _stack_size;
    } > RAM

    /*
     * Discard standard C sections we don't use
     */
    /DISCARD/ :
    {
        libc.a (*)
        libm.a (*)
        libgcc.a (*)
    }
}

/*
 * Symbol definitions for startup code
 */
_provide_sbss = _sbss;
_provide_ebss = _ebss;
_provide_sdata = _sdata;
_provide_edata = _edata;