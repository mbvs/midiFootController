#include "pico/stdlib.h"

#include "ButtonDebouncer.cpp"

int main(void)
{
    stdio_init_all();
    setvbuf(stdout, NULL, _IONBF, 0);
    printf("\033[2J\033[3J\033[H");
    printf("Midi Foot Controller running...\n");
    
    
    ButtonDebouncer buttons;
    buttons.init();

    while (true)
    {
        uint8_t pressed, released, long_pressed;
        buttons.poll(pressed, released, long_pressed);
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
