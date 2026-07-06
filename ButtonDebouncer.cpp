#include "pico/stdlib.h"
#include "hardware/timer.h"
#include "hardware/sync.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

class ButtonDebouncer
{
public:
    static constexpr uint8_t NUM_BUTTONS = 5;
    static constexpr uint8_t PIN_BASE = 2;
    static constexpr uint8_t LONG_PRESS_TICKS = 50;

    void init()
    {
        for (int i = 0; i < NUM_BUTTONS; i++)
        {
            gpio_init(PIN_BASE + i);
            gpio_set_dir(PIN_BASE + i, GPIO_IN);
            gpio_pull_up(PIN_BASE + i);
        }
        add_repeating_timer_us(10000, callback, this, &timer_);
    }

    // Call from main loop — atomically consume events
    void poll(uint8_t &pressed, uint8_t &released, uint8_t &long_pressed)
    {
        uint32_t save = save_and_disable_interrupts();
        pressed = pressed_;
        released = released_;
        long_pressed = long_pressed_;
        pressed_ = released_ = long_pressed_ = 0;
        restore_interrupts(save);
    }

    uint8_t state() const { return state_; }

private:
    static bool callback(struct repeating_timer *t)
    {
        auto *self = static_cast<ButtonDebouncer *>(t->user_data);
        self->tick();
        return true;
    }

    void tick()
    {
        uint8_t snapshot = ~(gpio_get_all() >> PIN_BASE) & 0x1F;
        history_[idx_++ & 3] = snapshot;

        uint8_t all_high = history_[0] & history_[1] & history_[2] & history_[3];
        uint8_t all_low = ~(history_[0] | history_[1] | history_[2] | history_[3]) & 0x1F;

        uint8_t newly_pressed = all_high & ~state_;
        uint8_t newly_released = all_low & state_;

        state_ = (state_ | newly_pressed) & ~newly_released;
        pressed_ |= newly_pressed;
        released_ |= newly_released;

        for (int i = 0; i < NUM_BUTTONS; i++)
        {
            uint8_t mask = 1u << i;
            if (newly_released & mask)
            {
                ticks_[i] = 0;
            }
            else if (state_ & mask)
            {
                if (ticks_[i] < LONG_PRESS_TICKS)
                    ticks_[i]++;
                else if (ticks_[i] == LONG_PRESS_TICKS)
                {
                    long_pressed_ |= mask;
                    ticks_[i]++;
                }
            }
        }
    }

    repeating_timer timer_;
    uint8_t history_[4] = {};
    uint8_t ticks_[NUM_BUTTONS] = {};
    uint8_t idx_ = 0;
    volatile uint8_t state_ = 0;
    volatile uint8_t pressed_ = 0;
    volatile uint8_t released_ = 0;
    volatile uint8_t long_pressed_ = 0;
};