#include "ButtonLEDs.h"
#include "hardware/clocks.h"
#include "ws2812.pio.h"

void ButtonLEDs::init() {
    pio_    = pio0;
    sm_     = pio_claim_unused_sm(pio_, true);
    uint offset = pio_add_program(pio_, &ws2812_program);
    ws2812_program_init(pio_, sm_, offset, DATA_PIN, 800000, false); // false = RGB not RGBW
    fill(COLOR_IDLE);
}

void ButtonLEDs::update(uint8_t pressed, uint8_t released, uint8_t long_pressed,
                         uint8_t btn_state) {
    for (int i = 0; i < NUM_LEDS; i++) {
        uint8_t mask = 1u << i;
        if      (pressed & mask)  leds_[i] = COLOR_PRESSED;
        else if (long_pressed      & mask)  leds_[i] = COLOR_LONG_PRESS;
        else if (released     & mask)  leds_[i] = COLOR_IDLE;
        // btn_state tells us what's currently held between events
        else if (btn_state    & mask)  leds_[i] = COLOR_LONG_PRESS;
    }

    show();
}

void ButtonLEDs::fill(uint32_t color) {
    for (auto &led : leds_) led = color;
    show();
}

void ButtonLEDs::show() {
    for (auto color : leds_)
        pio_sm_put_blocking(pio_, sm_, color << 8u);  // left-align into 32-bit word
}
