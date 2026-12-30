#include <stdio.h>
#include <unistd.h>
#include "led.h"

// Test LED on, off and blinking
int main(void)
{
    // Initialize the LED
    if (led_init() != 0)
        return 1;

    // Turn LED on for three seconds
    printf("LED ON\n");

    if (led_set(LED_ON) != 0)
        goto error;

    sleep(3);

    // Turn LED off for two seconds
    printf("LED OFF\n");

    if (led_set(LED_OFF) != 0)
        goto error;

    sleep(2);

    printf("LED BLINK\n");

    // Blink the LED five times
    for (int i = 0; i < 5; i++)
    {
        if (led_set(LED_ON) != 0)
            goto error;

        sleep(1);

        if (led_set(LED_OFF) != 0)
            goto error;

        sleep(1);
    }

    // Release LED resources
    led_close();

    printf("LED test completed\n");

    return 0;

error:
    led_close();
    return 1;
}
