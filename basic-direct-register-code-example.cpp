#include "pico/stdlib.h"
#include "hardware/structs/sio.h"
#include "hardware/structs/io_bank0.h"
#include <stdio.h>

// Pick some GPIOs to use
#define LED1 2
#define LED2 3
#define BTN  15

// Bit masks for those pins
#define LED1_MASK (1u << LED1)
#define LED2_MASK (1u << LED2)
#define BTN_MASK  (1u << BTN)

// Put a GPIO into SIO mode so the CPU can control it directly
static inline void gpio_select_sio(uint pin) {
    io_bank0_hw->io[pin].ctrl = 5;   // 5 = SIO function
}

// Make a pin an output
static inline void gpio_out_enable(uint pin) {
    sio_hw->gpio_oe_set = 1u << pin;
}

// Make a pin an input
static inline void gpio_out_disable(uint pin) {
    sio_hw->gpio_oe_clr = 1u << pin;
}

// Drive a pin high
static inline void gpio_write_high(uint pin) {
    sio_hw->gpio_set = 1u << pin;
}

// Drive a pin low
static inline void gpio_write_low(uint pin) {
    sio_hw->gpio_clr = 1u << pin;
}

// Read the current input state of a pin
static inline bool gpio_read(uint pin) {
    return (sio_hw->gpio_in & (1u << pin)) != 0;
}

void setup() {
    // Start USB serial output
    stdio_init_all();

    // Small delay so the serial monitor can connect
    sleep_ms(2000);

    // Route the pins to SIO so we can control them directly
    gpio_select_sio(LED1);
    gpio_select_sio(LED2);
    gpio_select_sio(BTN);

    // Set LED pins as outputs
    gpio_out_enable(LED1);
    gpio_out_enable(LED2);

    // Set button pin as input
    gpio_out_disable(BTN);

    // Start with LEDs off
    gpio_write_low(LED1);
    gpio_write_low(LED2);
}

void loop() {
    // With a pull-up button, pressed means LOW
    bool pressed = !gpio_read(BTN);

    if (pressed) {
        // Turn both LEDs on
        gpio_write_high(LED1);
        gpio_write_high(LED2);

        // Print status to serial console
        printf("Button pressed\n");
    } else {
        // Turn both LEDs off
        gpio_write_low(LED1);
        gpio_write_low(LED2);

        // Print status to serial console
        printf("Button released\n");
    }

    // Slow down the loop
    sleep_ms(200);
}