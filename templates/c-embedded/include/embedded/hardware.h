/*
 * hardware.h - Hardware register access patterns for embedded systems
 *
 * This header provides:
 * - MMIO (Memory-Mapped I/O) access patterns
 * - Bit manipulation helpers
 * - Volatile register access
 * - Common hardware definitions
 *
 * These patterns are designed for zero-overhead abstraction
 * over direct hardware access.
 */

#ifndef EMBEDDED_HARDWARE_H
#define EMBEDDED_HARDWARE_H

#include <stdint.h>

/* ==========================================================================
 * Volatile Register Access
 * ==========================================================================*/

/*
 * Read from a hardware register
 *
 * The volatile qualifier ensures the compiler generates a read instruction
 * rather than caching the value in a register.
 *
 * @param addr  Register address
 * @return      Current register value
 */
static inline uint32_t hw_read32(volatile uint32_t *addr)
{
    return *addr;
}

/*
 * Write to a hardware register
 *
 * @param addr  Register address
 * @param val   Value to write
 */
static inline void hw_write32(volatile uint32_t *addr, uint32_t val)
{
    *addr = val;
}

/*
 * Modify specific bits in a register
 *
 * @param addr   Register address
 * @param mask   Bit mask of bits to modify (1 = modify, 0 = keep)
 * @param value  New value for the masked bits
 */
static inline void hw_modify32(volatile uint32_t *addr, uint32_t mask, uint32_t value)
{
    uint32_t current = *addr;
    current = (current & ~mask) | (value & mask);
    *addr = current;
}

/* ==========================================================================
 * Bit Manipulation Helpers
 * ==========================================================================*/

/*
 * Set specific bits in a value
 *
 * @param value  Current value
 * @param mask   Bits to set (1 = set, 0 = unchanged)
 * @return       Modified value
 */
static inline uint32_t hw_set_bits(uint32_t value, uint32_t mask)
{
    return value | mask;
}

/*
 * Clear specific bits in a value
 *
 * @param value  Current value
 * @param mask   Bits to clear (1 = clear, 0 = unchanged)
 * @return       Modified value
 */
static inline uint32_t hw_clear_bits(uint32_t value, uint32_t mask)
{
    return value & ~mask;
}

/*
 * Check if specific bits are set
 *
 * @param value  Current value
 * @param mask   Bits to check
 * @return       Non-zero if all bits in mask are set, zero otherwise
 */
static inline int hw_bits_set(uint32_t value, uint32_t mask)
{
    return (value & mask) == mask;
}

/*
 * Extract a bit field from a value
 *
 * @param value    Current value
 * @param shift    Bit offset (0 = LSB)
 * @param width    Number of bits to extract
 * @return         Extracted bit field
 */
static inline uint32_t hw_extract_field(uint32_t value, uint32_t shift, uint32_t width)
{
    uint32_t mask = (1U << width) - 1U;
    return (value >> shift) & mask;
}

/*
 * Insert a bit field into a value
 *
 * @param value    Current value
 * @param field    New value for the field
 * @param shift    Bit offset (0 = LSB)
 * @param width    Number of bits in the field
 * @return         Modified value
 */
static inline uint32_t hw_insert_field(uint32_t value, uint32_t field, uint32_t shift, uint32_t width)
{
    uint32_t mask = (1U << width) - 1U;
    value &= ~(mask << shift);
    value |= (field & mask) << shift;
    return value;
}

/* ==========================================================================
 * Memory Barriers
 * ==========================================================================*/

/*
 * Compiler memory barrier
 * Prevents the compiler from reordering memory operations across this point.
 * Does NOT prevent CPU reordering.
 */
static inline void hw_memory_barrier(void)
{
    __asm__ volatile ("" ::: "memory");
}

/*
 * Full memory barrier
 * Ensures both compiler and CPU ordering of memory operations.
 */
static inline void hw_full_barrier(void)
{
    __asm__ volatile ("dmb ish" ::: "memory");
}

/* ==========================================================================
 * Wait/Delay Helpers
 * ==========================================================================*/

/*
 * Wait for an event (interrupt, flag, etc.)
 * Uses a processor-specific wait instruction.
 */
static inline void hw_wait_for_event(void)
{
    __asm__ volatile ("wfe");
}

/*
 * Wait for interrupt
 * Low-power wait instruction.
 */
static inline void hw_wait_for_interrupt(void)
{
    __asm__ volatile ("wfi");
}

/*
 * Send an event
 * Wakes another processor waiting on wfe.
 */
static inline void hw_send_event(void)
{
    __asm__ volatile ("sev");
}

/* ==========================================================================
 * Common Hardware Constants
 * ==========================================================================*/

/* Bit positions for commonly used flags */
#define HW_BIT_0   (1U << 0)
#define HW_BIT_1   (1U << 1)
#define HW_BIT_2   (1U << 2)
#define HW_BIT_3   (1U << 3)
#define HW_BIT_4   (1U << 4)
#define HW_BIT_5   (1U << 5)
#define HW_BIT_6   (1U << 6)
#define HW_BIT_7   (1U << 7)
#define HW_BIT_8   (1U << 8)
#define HW_BIT_9   (1U << 9)
#define HW_BIT_10  (1U << 10)
#define HW_BIT_11  (1U << 11)
#define HW_BIT_12  (1U << 12)
#define HW_BIT_13  (1U << 13)
#define HW_BIT_14  (1U << 14)
#define HW_BIT_15  (1U << 15)
#define HW_BIT_16  (1U << 16)
#define HW_BIT_17  (1U << 17)
#define HW_BIT_18  (1U << 18)
#define HW_BIT_19  (1U << 19)
#define HW_BIT_20  (1U << 20)
#define HW_BIT_21  (1U << 21)
#define HW_BIT_22  (1U << 22)
#define HW_BIT_23  (1U << 23)
#define HW_BIT_24  (1U << 24)
#define HW_BIT_25  (1U << 25)
#define HW_BIT_26  (1U << 26)
#define HW_BIT_27  (1U << 27)
#define HW_BIT_28  (1U << 28)
#define HW_BIT_29  (1U << 29)
#define HW_BIT_30  (1U << 30)
#define HW_BIT_31  (1U << 31)

/* Common masks */
#define HW_MASK_8   0xFFU
#define HW_MASK_16  0xFFFFU
#define HW_MASK_24  0xFFFFFFU
#define HW_MASK_32  0xFFFFFFFFU

/* ==========================================================================
 * Device ID and Status Patterns
 * ==========================================================================*/

/*
 * Device state enumeration (common pattern)
 */
typedef enum hw_device_state {
    HW_DEVICE_RESET    = 0,
    HW_DEVICE_READY    = 1,
    HW_DEVICE_BUSY     = 2,
    HW_DEVICE_ERROR    = 3,
    HW_DEVICE_TIMEOUT  = 4
} hw_device_state_t;

/*
 * Common status codes returned by hardware access functions
 */
typedef enum hw_status {
    HW_STATUS_OK       = 0,
    HW_STATUS_ERROR    = 1,
    HW_STATUS_BUSY     = 2,
    HW_STATUS_TIMEOUT  = 3,
    HW_STATUS_INVALID  = 4
} hw_status_t;

#endif /* EMBEDDED_HARDWARE_H */