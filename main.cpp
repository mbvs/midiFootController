#include "pico/stdlib.h"
#include "hardware/timer.h"
#include "hardware/sync.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>


// GPIO pin for each button
#define NUM_BUTTONS     5
static const uint BUTTON_PINS[NUM_BUTTONS] = {4};

// We only use the lower 4 bits of each history byte.
// 0x0F = all four samples were HIGH (pressed)
// 0x00 = all four samples were LOW  (released)
#define HISTORY_MASK    0x0F
#define DEBOUNCE_TICKS  4       // samples needed to confirm a state
#define SCAN_INTERVAL   10000   // 10 ms in microseconds

static volatile uint8_t  btn_history[NUM_BUTTONS];  // shift register per button
static volatile uint8_t  btn_state;                 // bitmask: bit N = button N stable state
static volatile uint8_t  btn_pressed;               // set on stable press  (cleared by app)
static volatile uint8_t  btn_released;              // set on stable release (cleared by app)

// Called by the timer every 10 ms on core 0 by default.
// Returns true to keep the timer repeating.
static bool debounce_callback(struct repeating_timer *t) {
    (void)t;

    for (int i = 0; i < NUM_BUTTONS; i++) {
        // Read the raw GPIO level (active-low buttons: pressed = 0, so invert).
        uint8_t sample = gpio_get(BUTTON_PINS[i]) ? 0 : 1;

        // Shift history left by 1, insert new sample in bit 0, keep only 4 bits.
        btn_history[i] = ((btn_history[i] << 1) | sample) & HISTORY_MASK;

        uint8_t mask = (1u << i);

        if (btn_history[i] == HISTORY_MASK) {
            // All 4 samples HIGH → stable press
            if (!(btn_state & mask)) {
                btn_state   |= mask;
                btn_pressed |= mask;   // signal to application
            }
        } else if (btn_history[i] == 0x00) {
            // All 4 samples LOW → stable release
            if (btn_state & mask) {
                btn_state    &= ~mask;
                btn_released |= mask;  // signal to application
            }
        }
        // Any mixed pattern → transient; ignore until stable
    }
    return true;
}

void buttons_init(void) {
    printf("buttons init\n");
    for (int i = 0; i < NUM_BUTTONS; i++) {
        gpio_init(BUTTON_PINS[i]);
        gpio_set_dir(BUTTON_PINS[i], GPIO_IN);
        gpio_pull_up(BUTTON_PINS[i]);   // assume active-low wiring
        btn_history[i] = 0x00;
        printf("initalized button %d!\n", i);
    }
    btn_state    = 0;
    btn_pressed  = 0;
    btn_released = 0;
    printf("buttons_init done\n");
    fflush(stdout);
}

int main(void) {
    stdio_init_all();
    setvbuf(stdout, NULL, _IONBF, 0);   // add this line
    printf("\033[2J\033[3J\033[H");
    printf("Program main\n");
    buttons_init();
    printf("Buttons initialized\n");

    struct repeating_timer timer;
    add_repeating_timer_us(SCAN_INTERVAL, debounce_callback, NULL, &timer);

    while (true) {
        // Atomically snapshot and clear the event flags.
        printf("Waiting for button events...\n");
        uint32_t save = save_and_disable_interrupts();
        uint8_t pressed  = btn_pressed;
        uint8_t released = btn_released;
        btn_pressed  = 0;
        btn_released = 0;
        restore_interrupts(save);

        for (int i = 0; i < NUM_BUTTONS; i++) {
            if (pressed  & (1u << i)) printf("BTN%d pressed\n",  i);
            if (released & (1u << i)) printf("BTN%d released\n", i);
        }

        tight_loop_contents();
    }
}
