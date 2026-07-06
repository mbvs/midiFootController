#include "pico/stdlib.h"
#include "hardware/timer.h"
#include "hardware/sync.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#include "ButtonDebouncer.cpp"   // or paste the class above into one 

#define SCAN_INTERVAL 10000 // 10 ms in microseconds
// Buttons on GPIOs 2–6 → mask = 0b1111100 = 0x7C, then shift down by 2
#define BTN_PIN_BASE 2
#define BTN_MASK (0x1Fu << BTN_PIN_BASE) // 5 bits starting at pin 2
#define NUM_BUTTONS 5
#define LONG_PRESS_TICKS 50 // 50 × 10 ms = 500 ms

// 4-sample history, but now per-button history is packed into 4 parallel uint8_t words.
// history[t] holds "which buttons were HIGH at sample tick t" as a 5-bit mask.
static volatile uint8_t sample_history[4]; // ring of 4 snapshots
static volatile uint8_t sample_idx;

static volatile uint8_t btn_state;
static volatile uint8_t btn_pressed;
static volatile uint8_t btn_released;
static volatile uint8_t btn_long_pressed;         // one-shot flag, like btn_pressed
static volatile uint8_t press_ticks[NUM_BUTTONS]; // counts ticks held since stable press

void print_binary8(uint8_t val)
{
    for (int b = 7; b >= 0; b--)
    {
        putchar((val & (1 << b)) ? '1' : '0');
    }
}

// Called by the timer every 10 ms on core 0 by default.
// Returns true to keep the timer repeating.
static bool debounce_callback(struct repeating_timer *t)
{
    (void)t;

    uint8_t snapshot = ~(gpio_get_all() >> BTN_PIN_BASE) & 0x1F;

    sample_history[sample_idx & 3] = snapshot;
    sample_idx++;

    uint8_t all_high = sample_history[0] & sample_history[1] & sample_history[2] & sample_history[3];
    uint8_t all_low = ~(sample_history[0] | sample_history[1] | sample_history[2] | sample_history[3]) & 0x1F;

    uint8_t newly_pressed = all_high & ~btn_state;
    uint8_t newly_released = all_low & btn_state;

    btn_state = (btn_state | newly_pressed) & ~newly_released;
    btn_pressed |= newly_pressed;
    btn_released |= newly_released;

    // Reset counters for any button that just released
    for (int i = 0; i < NUM_BUTTONS; i++)
    {
        uint8_t mask = 1u << i;
        if (newly_released & mask)
        {
            press_ticks[i] = 0;
        }
        else if (btn_state & mask)
        {
            // Saturate at LONG_PRESS_TICKS to avoid overflow
            if (press_ticks[i] < LONG_PRESS_TICKS)
            {
                press_ticks[i]++;
            }
            else if (press_ticks[i] == LONG_PRESS_TICKS)
            {
                btn_long_pressed |= mask;
                press_ticks[i]++; // go to LONG_PRESS_TICKS+1 so flag fires only once
            }
        }
    }

    return true;
}

void buttons_init(void)
{
    for (int i = 0; i < NUM_BUTTONS; i++)
    {
        gpio_init(BTN_PIN_BASE + i);
        gpio_set_dir(BTN_PIN_BASE + i, GPIO_IN);
        gpio_pull_up(BTN_PIN_BASE + i); // assume active-low wiring
        press_ticks[i] = 0;
        printf("Initialized button %d\n", i);
    }
    btn_state = 0;
    btn_pressed = 0;
    btn_released = 0;
}

int main(void)
{
    stdio_init_all();
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("\033[2J\033[3J\033[H");
    printf("Program main\n");
    buttons_init();
    printf("Buttons initialized\n");

    struct repeating_timer timer;
    add_repeating_timer_us(SCAN_INTERVAL, debounce_callback, NULL, &timer);

    while (true)
    {
        // Atomically snapshot and clear the event flags.
        uint32_t save = save_and_disable_interrupts();
        uint8_t pressed = btn_pressed;
        uint8_t released = btn_released;
        uint8_t long_pressed = btn_long_pressed;
        btn_pressed = 0;
        btn_released = 0;
        btn_long_pressed = 0;
        restore_interrupts(save);

        for (int i = 0; i < NUM_BUTTONS; i++)
        {
            if (pressed & (1u << i))
                printf("BTN%d pressed\n", i);
            if (released & (1u << i))
                printf("BTN%d released\n", i);
            if (long_pressed & (1u << i))
                printf("BTN%d long pressed\n", i);
        }

        tight_loop_contents();
    }
}
