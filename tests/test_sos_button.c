#include <stdio.h>
#include <unistd.h>
#include "sos_button.h"

// Test the physical SOS button
int main(void)
{
    int result;

    // Initialize the SOS button
    if (sos_button_init() != 0)
        return 1;

    printf("SOS button ready\n");
    fflush(stdout);

    while (1)
    {
        // Check for a new button press
        result = sos_button_poll();

        // Stop on GPIO error
        if (result < 0)
            break;

        if (result == 1)
        {
            printf("SOS button pressed!\n");
            fflush(stdout);
        }

        // Short delay between readings
        usleep(5000);
    }

    // Release GPIO resources
    sos_button_close();

    return 1;
}
