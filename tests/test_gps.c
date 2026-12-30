#include <stdio.h>
#include <unistd.h>
#include "gps_module.h"

// Test the GPS module
int main(void)
{
    double latitude;
    double longitude;
    int i;

    // Start the GPS thread
    if (gps_start() != 0)
    {
        return 1;
    }

    // Check GPS position five times
    for (i = 0; i < 5; i++)
    {
        if (gps_get_position(&latitude, &longitude) == 1)
        {
            printf("GPS valid: %f, %f\n",
                   latitude, longitude);
        }
        else
        {
            printf("GPS unavailable\n");
        }

        // Wait one second between readings
        sleep(1);
    }

    // Stop the GPS thread
    gps_stop();

    return 0;
}
