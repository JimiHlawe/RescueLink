#include <stdio.h>
#include "keypad.h"

// Test the keypad module
int main(void)
{
    int key;

    // Initialize the keypad
    if (keypad_init() != 0)
        return 1;

    printf("Keypad module ready\n");
    fflush(stdout);

    while (1)
    {
        // Wait for a button press
        key = keypad_read();

        // Stop on error
        if (key < 0)
            break;

        // Display the detected button
        printf("Button: %c\n", key);
        fflush(stdout);
    }

    // Release GPIO resources
    keypad_close();

    return 1;
}
