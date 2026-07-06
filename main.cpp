#include "pico/stdlib.h"
#include "stdio.h"

#include "ButtonDebouncer.h"
#include "ButtonLEDs.h"


int main(void)
{
    stdio_init_all();
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("\033[2J\033[3J\033[H");
    printf("Midi Foot Controller running...\n");
    
    
    ButtonDebouncer buttons;
    ButtonLEDs      leds;
    buttons.init();
    leds.init();

    while (true)
    {
        uint8_t pressed, released, long_pressed;
        buttons.poll(pressed, released, long_pressed);
        // Pass btn_state so held buttons stay lit between events
        leds.update(pressed, released, long_pressed, buttons.state());

        for (int i = 0; i < buttons.NUM_BUTTONS; i++)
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
