#include "led.h"

#ifdef RESCUELINK_RPI

#include <stdio.h>
#include <gpiod.h> // GPIO operations

#define LED_GPIO 26 // LED GPIO number

// GPIO chip and LED line
static struct gpiod_chip *chip;
static struct gpiod_line *line;


// Initialize the LED.
// Return 0 on success, -1 on error.
int led_init(void)
{
    // Open the GPIO chip
    chip = gpiod_chip_open("/dev/gpiochip0");

    if (chip == NULL)
    {
        perror("LED GPIO chip");
        return -1;
    }

    // Get the LED GPIO line
    line = gpiod_chip_get_line(chip, LED_GPIO);

    // Configure the line as output with LED initially off
    if (line == NULL ||
        gpiod_line_request_output(line, "led", LED_OFF) < 0)
    {
        perror("LED init");

        // Release GPIO resources on failure
        gpiod_chip_close(chip);
        chip = NULL;
        line = NULL;

        return -1;
    }

    return 0;
}


// Turn LED on or off.
// Return 0 on success, -1 on error.
int led_set(int value)
{
    // Check if the LED is initialized
    if (line == NULL)
        return -1;

    // Set the GPIO output value
    if (gpiod_line_set_value(line, value) < 0)
    {
        perror("LED set");
        return -1;
    }

    return 0;
}


// Turn off the LED and release GPIO resources
void led_close(void)
{
    if (chip != NULL)
    {
        led_set(LED_OFF);
        gpiod_chip_close(chip);

        chip = NULL;
        line = NULL;
    }
}

#else

// Mock implementation for the VM without a physical LED

int led_init(void)
{
    return 0;
}


int led_set(int value)
{
    // Ignore the value because there is no LED in the VM
    (void)value;

    return 0;
}


void led_close(void)
{
    // No GPIO resources to release
}

#endif
