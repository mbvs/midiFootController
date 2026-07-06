#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "ws2812.pio.h"

class ButtonLEDs {
public:
    static constexpr uint NUM_LEDS   = 5;
    static constexpr uint DATA_PIN   = 7;   // connects to DIN of first LED

    // Colours for each button state
    static constexpr uint32_t COLOR_IDLE        = grb(0,   0,  20);  // dim blue
    static constexpr uint32_t COLOR_PRESSED     = grb(0,  80,   0);  // green
    static constexpr uint32_t COLOR_LONG_PRESS  = grb(80,  0,   0);  // red
    static constexpr uint32_t COLOR_OFF         = grb(0,   0,   0);

    void init() {
        pio_    = pio0;
        sm_     = pio_claim_unused_sm(pio_, true);
        uint offset = pio_add_program(pio_, &ws2812_program);
        ws2812_program_init(pio_, sm_, offset, DATA_PIN, 800000, false); // false = RGB not RGBW
        fill(COLOR_IDLE);
    }

    // Call from main loop after polling buttons
    void update(uint8_t pressed, uint8_t released, uint8_t long_pressed,
                uint8_t btn_state) {
        for (int i = 0; i < NUM_LEDS; i++) {
            uint8_t mask = 1u << i;
            if      (long_pressed & mask)  leds_[i] = COLOR_LONG_PRESS;
            else if (pressed      & mask)  leds_[i] = COLOR_PRESSED;
            else if (released     & mask)  leds_[i] = COLOR_IDLE;
            // btn_state tells us what's currently held between events
            else if (btn_state    & mask)  leds_[i] = COLOR_PRESSED;
        }
        show();
    }

    void fill(uint32_t color) {
        for (auto &led : leds_) led = color;
        show();
    }

private:
    // PL9823/WS2812 use GRB order, not RGB
    static constexpr uint32_t grb(uint8_t r, uint8_t g, uint8_t b) {
        return (static_cast<uint32_t>(g) << 16)
             | (static_cast<uint32_t>(r) <<  8)
             |  static_cast<uint32_t>(b);
    }

    void show() {
        for (auto color : leds_)
            pio_sm_put_blocking(pio_, sm_, color << 8u);  // left-align into 32-bit word
    }

    PIO      pio_;
    uint     sm_;
    uint32_t leds_[NUM_LEDS] = {};
};