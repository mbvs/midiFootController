#include "ButtonLEDs.h"
#include "hardware/clocks.h"
#include "ws2812.pio.h"

void ButtonLEDs::init()
{
    pio_ = pio0;
    sm_ = pio_claim_unused_sm(pio_, true);
    uint offset = pio_add_program(pio_, &ws2812_program);
    ws2812_program_init(pio_, sm_, offset, DATA_PIN, 800000, false); // false = RGB not RGBW
    fill(COLOR_IDLE);
}

void ButtonLEDs::update(uint8_t pressed, uint8_t released, uint8_t long_pressed,
                        uint8_t btn_state)
{
    for (int i = 0; i < NUM_LEDS; i++)
    {
        uint8_t mask = 1u << i;

        if (long_pressed & mask)
        {
            leds_[i] = COLOR_LONG_PRESS;
            long_press_active_ |= mask;
        }
        else if (released & mask)
        {
            leds_[i] = COLOR_IDLE;
            long_press_active_ &= ~mask;
        }
        else if (long_press_active_ & mask)
        {
            leds_[i] = COLOR_LONG_PRESS;
        }
        else if ((pressed & mask) || (btn_state & mask))
        {
            leds_[i] = COLOR_PRESS;
        }
        else
        {
            leds_[i] = COLOR_IDLE;
        }
    }

    show();
}

void ButtonLEDs::fill(uint32_t color)
{
    for (auto &led : leds_)
        led = color;
    show();
}

void ButtonLEDs::set_led_color(uint8_t index, uint32_t color)
{
    for (int i = 0; i < NUM_LEDS; i++)
    {
        leds_[i] = (i == index) ? color : COLOR_IDLE;
    }

    show();
}

void ButtonLEDs::show()
{
    for (auto color : leds_)
        pio_sm_put_blocking(pio_, sm_, color << 8u); // left-align into 32-bit word
}
