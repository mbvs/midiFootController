#pragma once

#include "hardware/pio.h"

// PL9823/WS2812 use GRB order, not RGB
static constexpr uint32_t grb(uint8_t r, uint8_t g, uint8_t b) {
    return (static_cast<uint32_t>(g) << 16)
         | (static_cast<uint32_t>(r) <<  8)
         |  static_cast<uint32_t>(b);
}

class ButtonLEDs {
public:
    static constexpr uint NUM_LEDS   = 5;
    static constexpr uint DATA_PIN   = 7;   // connects to DIN of first LED

    // Colours for each button state                  r    g    b
    static constexpr uint32_t COLOR_IDLE        = grb(0,   0,  20);  // dim blue
    static constexpr uint32_t COLOR_PRESS       = grb(0,  80,   0);  // green
    static constexpr uint32_t COLOR_LONG_PRESS  = grb(80,  0,  0);   // red
    static constexpr uint32_t COLOR_OFF         = grb(0,   0,   0);

    void init();

    // Call from main loop after polling buttons
    void update(uint8_t pressed, uint8_t released, uint8_t long_pressed,
                uint8_t btn_state);

    void fill(uint32_t color);
    void set_led_color(uint8_t index, uint32_t color);

private:
    void show();

    PIO      pio_;
    uint     sm_;
    uint32_t leds_[NUM_LEDS] = {};
    uint8_t long_press_active_ = 0;
};