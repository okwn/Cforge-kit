/*
 * main.c - Embedded application main entry point
 *
 * A minimal LED blink example demonstrating:
 * - No dynamic memory allocation (no heap)
 * - Watchdog timer concept
 * - Interrupt handler sketch
 * - MMIO register access patterns
 *
 * This template runs on QEMU-hosted ARM ( vexpress-a9 or realview-pbx-a9 )
 */

#include <stdint.h>
#include "embedded/hardware.h"
#include "embedded/assert.h"

/* ==========================================================================
 * Configuration
 * ========================================================================== */

/* System clock frequency in Hz (real hardware would read this from somewhere) */
#define SYSTEM_CLOCK_HZ 100000000UL

/* Simple software delay (not accurate, but works for LED blinking) */
#define BLINK_DELAY_MS 500

/* ==========================================================================
 * Peripheral Register Definitions (MMIO)
 * ========================================================================== */

/*
 * Example: GPIO Register Block for ARM PrimeCell GPIO (RealView)
 * These addresses would be specific to the target hardware.
 * For QEMU vexpress-a9: base address is 0x1001_3000
 */
typedef struct {
    volatile uint32_t DATA;       /* 0x000: Data Register */
    volatile uint32_t DIR;        /* 0x400: Direction Register */
    volatile uint32_t IS;         /* 0x404: Interrupt Sense */
    volatile uint32_t IBE;        /* 0x408: Interrupt Both Edges */
    volatile uint32_t IEV;        /* 0x40C: Interrupt Event */
    volatile uint32_t IE;         /* 0x410: Interrupt Mask */
    volatile uint32_t RIS;        /* 0x414: Raw Interrupt Status */
    volatile uint32_t MIS;        /* 0x418: Masked Interrupt Status */
    volatile uint32_t IC;         /* 0x41C: Interrupt Clear */
    volatile uint32_t PER;        /* 0x420: Peripheral ID Register */
    volatile uint32_t PDR;        /* 0x424: Pull-Down Register */
    volatile uint32_t DSR;        /* 0x428: Drive Strength Register */
    volatile uint32_t SLR;        /* 0x42C: Slew Rate Register */
    volatile uint32_t DEN;        /* 0x430: Digital Enable Register */
} gpio_regs_t;

/*
 * Watchdog Timer Register Block
 * Example register layout for a typical watchdog
 */
typedef struct {
    volatile uint32_t LOAD;      /* 0x000: Load value */
    volatile uint32_t VALUE;      /* 0x004: Current value */
    volatile uint32_t CONTROL;    /* 0x008: Control register */
    volatile uint32_t INTCLR;    /* 0x00C: Interrupt clear */
    volatile uint32_t RIS;        /* 0x010: Raw interrupt status */
    volatile uint32_t MIS;        /* 0x014: Masked interrupt status */
    volatile uint32_t RESERVED[(0xC00 - 0x18) / sizeof(uint32_t)];
    volatile uint32_t LOCK;       /* 0xC00: Lock register */
    volatile uint32_t ITCR;      /* 0xF00: Integration test control */
    volatile uint32_t ITOP;      /* 0xF04: Integration test output */
} watchdog_regs_t;

/*
 * Device base addresses (QEMU virt machine)
 * These would come from a device header in real code
 */
#define GPIO0_BASE ((uintptr_t)0x1001C000)
#define GPIO1_BASE ((uintptr_t)0x1001D000)
#define WATCHDOG_BASE ((uintptr_t)0x1001E000)

/* Accessors for peripherals */
#define GPIO0 ((gpio_regs_t *)GPIO0_BASE)
#define WATCHDOG ((watchdog_regs_t *)WATCHDOG_BASE)

/* ==========================================================================
 * Watchdog Timer Functions
 * ========================================================================== */

/*
 * Watchdog control register bits
 */
#define WATCHDOG_CONTROL_RESEN   (1U << 1)  /* Reset enable */
#define WATCHDOG_CONTROL_INTEN  (1U << 0)  /* Interrupt enable */

/*
 * Initialize the watchdog timer
 *
 * @param timeout_ms  Timeout in milliseconds
 * @param enable_reset  If true, enable system reset on timeout
 *
 * Note: This is a sketch - actual implementation would be hardware-specific
 */
void watchdog_init(uint32_t timeout_ms, int enable_reset)
{
    uint32_t load_value = (SYSTEM_CLOCK_HZ / 1000) * timeout_ms;

    /* Disable watchdog first */
    WATCHDOG->CONTROL = 0;

    /* Set timeout value */
    WATCHDOG->LOAD = load_value;

    /* Clear any pending interrupt */
    WATCHDOG->INTCLR = 1;

    /* Enable watchdog */
    WATCHDOG->CONTROL = WATCHDOG_CONTROL_INTEN;
    if (enable_reset) {
        WATCHDOG->CONTROL |= WATCHDOG_CONTROL_RESEN;
    }
}

/*
 * Feed the watchdog (kick it to prevent reset)
 *
 * Call this periodically before the watchdog times out.
 */
void watchdog_feed(void)
{
    /* Clear the interrupt and reload the counter */
    WATCHDOG->INTCLR = 1;
}

/*
 * Get watchdog current value (in milliseconds)
 */
uint32_t watchdog_get_time_remaining_ms(void)
{
    uint32_t value = WATCHDOG->VALUE;
    return value / (SYSTEM_CLOCK_HZ / 1000);
}

/* ==========================================================================
 * LED Blink Example (using GPIO)
 * ========================================================================== */

/*
 * LED state variable
 * Note: Using a static variable here - no heap allocation
 */
static volatile uint32_t g_led_state = 0;

/*
 * Initialize GPIO for LED output
 *
 * @param gpio   Pointer to GPIO registers
 * @param pin    Pin number (0-31)
 */
void led_init(gpio_regs_t *gpio, uint32_t pin)
{
    /* Sanity check - pin must be valid */
    EMBEDDED_ASSERT(pin < 32, "Invalid LED pin");

    /* Set pin as output */
    gpio->DIR |= (1U << pin);

    /* Enable digital function */
    gpio->DEN |= (1U << pin);

    /* Start with LED off */
    gpio->DATA &= ~(1U << pin);
}

/*
 * Turn LED on
 */
void led_on(gpio_regs_t *gpio, uint32_t pin)
{
    gpio->DATA |= (1U << pin);
    g_led_state = 1;
}

/*
 * Turn LED off
 */
void led_off(gpio_regs_t *gpio, uint32_t pin)
{
    gpio->DATA &= ~(1U << pin);
    g_led_state = 0;
}

/*
 * Toggle LED state
 * Returns: new state (1 = on, 0 = off)
 */
int led_toggle(gpio_regs_t *gpio, uint32_t pin)
{
    if (gpio->DATA & (1U << pin)) {
        led_off(gpio, pin);
    } else {
        led_on(gpio, pin);
    }
    return g_led_state;
}

/*
 * Simple delay using a software loop
 *
 * @param ms  Milliseconds to delay
 *
 * Note: This is not accurate timing, just a rough delay.
 *       Real code would use a hardware timer or RTOS tick.
 */
void delay_ms(uint32_t ms)
{
    volatile uint32_t count = SYSTEM_CLOCK_HZ / 1000 * ms / 4;
    while (count--) {
        __asm__ volatile ("nop");
    }
}

/* ==========================================================================
 * Interrupt Handler Sketch
 * ========================================================================== */

/*
 * Global interrupt enable/disable
 * These are architecture-specific (ARM Cortex-M example)
 */
void enable_interrupts(void)
{
    __asm__ volatile ("cpsie i");
}

void disable_interrupts(void)
{
    __asm__ volatile ("cpsid i");
}

/*
 * Example: Timer interrupt handler
 * This is a sketch - actual implementation would depend on the timer hardware
 */
volatile uint32_t g_timer_ticks = 0;

void timer_interrupt_handler(void)
{
    g_timer_ticks++;

    /* In real code: acknowledge the timer interrupt */
    /* TIMER->INTCLR = 1; */
}

/*
 * Example: UART receive interrupt handler
 * Shows how interrupts might process incoming data
 */
#define UART_BUFFER_SIZE 64
static char uart_rx_buffer[UART_BUFFER_SIZE];
static volatile uint32_t uart_rx_head = 0;
static volatile uint32_t uart_rx_tail = 0;

int uart_can_read(void)
{
    return uart_rx_head != uart_rx_tail;
}

char uart_read(void)
{
    if (uart_rx_head != uart_rx_tail) {
        char c = uart_rx_buffer[uart_rx_tail];
        uart_rx_tail = (uart_rx_tail + 1) % UART_BUFFER_SIZE;
        return c;
    }
    return 0;
}

void uart_interrupt_handler(char c)
{
    uint32_t next_head = (uart_rx_head + 1) % UART_BUFFER_SIZE;
    if (next_head != uart_rx_tail) {
        uart_rx_buffer[uart_rx_head] = c;
        uart_rx_head = next_head;
    }
    /* Buffer overflow - drop oldest or discard new */
}

/* ==========================================================================
 * Main Application
 * ========================================================================== */

/*
 * Application initialization
 */
void app_init(void)
{
    /* Initialize LED on GPIO pin 10 (example) */
    led_init(GPIO0, 10);

    /* Initialize watchdog with 1 second timeout */
    watchdog_init(1000, 1);

    /* Enable interrupts */
    enable_interrupts();
}

/*
 * Main application loop
 * This runs continuously on the bare-metal system
 */
void app_main(void)
{
    uint32_t loop_count = 0;

    while (1) {
        /* Feed the watchdog to prevent reset */
        watchdog_feed();

        /* Toggle the LED */
        int state = led_toggle(GPIO0, 10);

        /* In debug mode, we might output something */
#ifdef DEBUG
        (void)state;  /* Suppress unused variable warning */
#endif

        /* Delay between toggles */
        delay_ms(BLINK_DELAY_MS);

        loop_count++;

#ifdef DEBUG
        /* With DEBUG defined and a UART, we could print periodically */
        /* if (loop_count % 100 == 0) { uart_print("Still running...\r\n"); } */
#endif

        /* Demonstrate that we're not using the heap */
        EMBEDDED_ASSERT(loop_count > 0, "Loop count must be positive");
    }
}

/*
 * The actual main() function
 *
 * In a bare-metal environment, main() is called from startup code.
 */
int main(void)
{
    /* Initialize hardware */
    app_init();

    /* Run the main application loop */
    app_main();

    /* main() should never return on bare metal */
    while (1) {
        __asm__ volatile ("wfi");  /* Wait for interrupt */
    }
    return 0;
}