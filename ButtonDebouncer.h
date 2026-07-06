#pragma once

#include "pico/stdlib.h"
#include "hardware/timer.h"

class ButtonDebouncer
{
public:
    using EventCallback = void (*)(uint8_t button_number);

    static constexpr uint8_t NUM_BUTTONS = 5;
    static constexpr uint8_t PIN_BASE = 2;
    static constexpr uint8_t LONG_PRESS_TICKS = 50;

    void init(EventCallback on_pressed = nullptr,
              EventCallback on_released = nullptr,
              EventCallback on_long_pressed = nullptr);

    // Call from main loop — atomically consume events
    void poll(uint8_t &pressed, uint8_t &released, uint8_t &long_pressed);

    uint8_t state() const { return state_; }

private:
    static bool callback(struct repeating_timer *t);
    void tick();
    void dispatch_callbacks(uint8_t pressed, uint8_t released, uint8_t long_pressed);

    repeating_timer timer_;
    uint8_t history_[4] = {};
    uint8_t ticks_[NUM_BUTTONS] = {};
    uint8_t idx_ = 0;
    volatile uint8_t state_ = 0;
    volatile uint8_t pressed_ = 0;
    volatile uint8_t released_ = 0;
    volatile uint8_t long_pressed_ = 0;
    EventCallback on_pressed_cb_ = nullptr;
    EventCallback on_released_cb_ = nullptr;
    EventCallback on_long_pressed_cb_ = nullptr;
};