#include "pico/stdlib.h"
#include "stdio.h"

#include "ButtonDebouncer.h"
#include "ButtonLEDs.h"

    ButtonDebouncer buttons;
    ButtonLEDs      leds;

static void on_button_pressed(uint8_t button) {
    printf("BTN%d pressed\n", button);
    leds.set_led_color(button, ButtonLEDs::COLOR_PRESS);
}

static void on_button_released(uint8_t button) {
    printf("BTN%d released\n", button);
}

static void on_button_long_pressed(uint8_t button) {
    printf("BTN%d long pressed\n", button);
    leds.set_led_color(button, ButtonLEDs::COLOR_LONG_PRESS);
}

int main(void)
{
    stdio_init_all();
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("\033[2J\033[3J\033[H");
    printf("Midi Foot Controller running...\n");
    
    
    buttons.init(on_button_pressed, on_button_released, on_button_long_pressed);
    leds.init();

    while (true)
    {
        uint8_t pressed, released, long_pressed;
        buttons.poll(pressed, released, long_pressed);
        // // Pass btn_state so held buttons stay lit between events
        // leds.update(pressed, released, long_pressed, buttons.state());

        tight_loop_contents();
    }
}
