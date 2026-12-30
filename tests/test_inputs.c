#include <stdio.h>
#include <unistd.h>
#include "keypad.h"
#include "sos_button.h"

// Test the keypad and SOS button together
int main(void)
{
    int key;
    int sos;

    // Initialize the keypad
    if (keypad_init() != 0)
        return 1;

    // Initialize the SOS button
    if (sos_button_init() != 0)
    {
        keypad_close();
        return 1;
    }

    printf("Input test ready\n");
    fflush(stdout);

    while (1)
    {
        // Check both inputs
        sos = sos_button_poll();
        key = keypad_poll();

        // Stop on input error
        if (sos < 0 || key < 0)
            break;

        // Give SOS button priority
        if (sos == 1)
        {
            printf("SOS button pressed!\n");
            fflush(stdout);
        }
        else if (key != 0)
        {
            printf("Keypad: %c\n", key);
            fflush(stdout);
        }

        // Delay between input checks
        usleep(3000);
    }

    // Release input resources
    sos_button_close();
    keypad_close();

    return 1;
}
