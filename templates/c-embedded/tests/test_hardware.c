/*
 * test_hardware.c - Tests for embedded hardware access patterns
 *
 * These tests verify the MMIO and bit manipulation utilities.
 * They are designed to run on the HOST machine, not on bare metal.
 *
 * The embedded target code would be tested via:
 * 1. Host-based unit tests (this file)
 * 2. QEMU/gdb debugging
 * 3. On-target integration tests
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <assert.h>

#include "embedded/hardware.h"
#include "embedded/assert.h"

/* ==========================================================================
 * Test helpers
 * ==========================================================================*/

static int g_tests_run = 0;
static int g_tests_passed = 0;

#define TEST_START(name) \
    do { \
        printf("  %s... ", name); \
        g_tests_run++; \
    } while (0)

#define TEST_PASS() \
    do { \
        printf("PASS\n"); \
        g_tests_passed++; \
    } while (0)

#define TEST_FAIL(msg) \
    do { \
        printf("FAIL: %s\n", msg); \
    } while (0)

/* ==========================================================================
 * Test: Volatile Read/Write
 * ==========================================================================*/

void test_volatile_access(void)
{
    TEST_START("Volatile read/write");

    volatile uint32_t reg = 0x12345678;

    uint32_t val = hw_read32(&reg);
    if (val != 0x12345678) {
        TEST_FAIL("Read value mismatch");
        return;
    }

    hw_write32(&reg, 0xDEADBEEF);
    if (reg != 0xDEADBEEF) {
        TEST_FAIL("Write value mismatch");
        return;
    }

    TEST_PASS();
}

/* ==========================================================================
 * Test: Bit Manipulation
 * ==========================================================================*/

void test_bit_manipulation(void)
{
    TEST_START("Bit manipulation helpers");

    /* Test set_bits */
    if (hw_set_bits(0x00, 0x0F) != 0x0F) {
        TEST_FAIL("set_bits failed");
        return;
    }

    /* Test clear_bits */
    if (hw_clear_bits(0xFF, 0x0F) != 0xF0) {
        TEST_FAIL("clear_bits failed");
        return;
    }

    /* Test bits_set */
    if (!hw_bits_set(0xFF, 0x0F) || hw_bits_set(0x0F, 0xF0)) {
        TEST_FAIL("bits_set failed");
        return;
    }

    /* Test extract_field */
    uint32_t value = 0xABCD;
    if (hw_extract_field(value, 8, 8) != 0xCD) {
        TEST_FAIL("extract_field failed");
        return;
    }

    /* Test insert_field */
    value = 0x1234;
    value = hw_insert_field(value, 0xAB, 8, 8);
    if (value != 0x1AB4) {
        TEST_FAIL("insert_field failed");
        return;
    }

    TEST_PASS();
}

/* ==========================================================================
 * Test: Register Modify
 * ==========================================================================*/

void test_register_modify(void)
{
    TEST_START("Register modify");

    volatile uint32_t reg = 0xFFFF0000;

    /* Set lower 16 bits */
    hw_modify32(&reg, 0xFFFF, 0x1234);
    if (reg != 0xFFFF1234) {
        TEST_FAIL("modify32 set bits failed");
        return;
    }

    /* Clear upper 16 bits */
    hw_modify32(&reg, 0xFFFF0000, 0);
    if (reg != 0x1234) {
        TEST_FAIL("modify32 clear bits failed");
        return;
    }

    TEST_PASS();
}

/* ==========================================================================
 * Test: Common Bit Constants
 * ==========================================================================*/

void test_bit_constants(void)
{
    TEST_START("Bit constants");

    if (HW_BIT_0 != 0x1U ||
        HW_BIT_1 != 0x2U ||
        HW_BIT_15 != 0x8000U ||
        HW_BIT_31 != 0x80000000U) {
        TEST_FAIL("Bit constants incorrect");
        return;
    }

    if (HW_MASK_8 != 0xFFU ||
        HW_MASK_16 != 0xFFFFU ||
        HW_MASK_32 != 0xFFFFFFFFU) {
        TEST_FAIL("Mask constants incorrect");
        return;
    }

    TEST_PASS();
}

/* ==========================================================================
 * Test: Memory Barriers
 * ==========================================================================*/

void test_memory_barriers(void)
{
    TEST_START("Memory barriers");

    /* These just verify the functions exist and don't crash */
    hw_memory_barrier();
    hw_full_barrier();

    TEST_PASS();
}

/* ==========================================================================
 * Test: Wait Instructions (existence only)
 * ==========================================================================*/

void test_wait_instructions(void)
{
    TEST_START("Wait instructions");

    /* These just verify the functions exist and don't crash */
    /* On a real embedded system, they would execute actual wait instructions */
    hw_wait_for_event();
    hw_wait_for_interrupt();
    hw_send_event();

    TEST_PASS();
}

/* ==========================================================================
 * Test: Static Assertions
 * ==========================================================================*/

void test_static_assertions(void)
{
    TEST_START("Static assertions");

    /* These should compile successfully if the assertions pass */
    EMBEDDED_STATIC_ASSERT(sizeof(uint32_t) == 4, "uint32_t must be 32 bits");
    EMBEDDED_STATIC_ASSERT(sizeof(uint16_t) == 2, "uint16_t must be 16 bits");
    EMBEDDED_STATIC_ASSERT(sizeof(uint8_t) == 1, "uint8_t must be 8 bits");

    /* Test that we can disable assertions with NDEBUG before including assert.h */
#ifndef NDEBUG
    /* Verify the static assert macro itself works */
    _Static_assert(1 == 1, "Basic static assert");
#endif

    TEST_PASS();
}

/* ==========================================================================
 * Test: Hardware Status Types
 * ==========================================================================*/

void test_hw_status(void)
{
    TEST_START("Hardware status types");

    if (HW_STATUS_OK != 0 ||
        HW_STATUS_ERROR != 1 ||
        HW_STATUS_BUSY != 2 ||
        HW_STATUS_TIMEOUT != 3 ||
        HW_STATUS_INVALID != 4) {
        TEST_FAIL("HW status values incorrect");
        return;
    }

    if (HW_DEVICE_RESET != 0 ||
        HW_DEVICE_READY != 1 ||
        HW_DEVICE_BUSY != 2 ||
        HW_DEVICE_ERROR != 3 ||
        HW_DEVICE_TIMEOUT != 4) {
        TEST_FAIL("HW device state values incorrect");
        return;
    }

    TEST_PASS();
}

/* ==========================================================================
 * Test: Compile-Time Size Checks
 * ==========================================================================*/

void test_size_checks(void)
{
    TEST_START("Compile-time size checks");

    /* These verify the sizes match what we expect */
    #define CHECK_SIZE(type, expected) \
        EMBEDDED_STATIC_ASSERT(sizeof(type) == (expected), \
            "Size of " #type " is not " #expected)

    CHECK_SIZE(uint8_t, 1);
    CHECK_SIZE(uint16_t, 2);
    CHECK_SIZE(uint32_t, 4);
    CHECK_SIZE(int, 4);
    CHECK_SIZE(void*, sizeof(void*));

    #undef CHECK_SIZE

    TEST_PASS();
}

/* ==========================================================================
 * Main
 * ==========================================================================*/

int main(void)
{
    printf("=== Embedded Hardware Tests (Host) ===\n\n");

    /* MMIO and bit manipulation tests */
    test_volatile_access();
    test_bit_manipulation();
    test_register_modify();
    test_bit_constants();

    /* Memory barrier and wait tests */
    test_memory_barriers();
    test_wait_instructions();

    /* Type and constant tests */
    test_static_assertions();
    test_hw_status();
    test_size_checks();

    printf("\n=== Results: %d/%d passed ===\n", g_tests_passed, g_tests_run);

    if (g_tests_passed == g_tests_run) {
        printf("All tests PASSED\n");
        return 0;
    } else {
        printf("Some tests FAILED\n");
        return 1;
    }
}