#include <stdio.h>
#include <gpiod.h> // GPIO operations
#include "sos_button.h"

#define SOS_GPIO 24        // SOS button GPIO number
#define DEBOUNCE_SAMPLES 3 // Required stable readings

// GPIO chip and button line
static struct gpiod_chip *chip;
static struct gpiod_line *button;

// Debounce and button press control
static int previous_value = 1; // Previous GPIO value
static int stable_count = 0;   // Number of stable readings
static int armed = 0;          // Ready for a new press


// Release GPIO resources
void sos_button_close(void)
{
    if (chip != NULL)
    {
        gpiod_chip_close(chip);
        chip = NULL;
    }
}


// Initialize the SOS button.
// Return 0 on success, -1 on error.
int sos_button_init(void)
{
    // Open GPIO chip
    chip = gpiod_chip_open("/dev/gpiochip0");

    if (chip == NULL)
    {
        perror("GPIO chip");
        return -1;
    }

    // Get the button GPIO line
    button = gpiod_chip_get_line(chip, SOS_GPIO);

    if (button == NULL)
        goto error;

    // Configure button as input with internal pull-up.
    // Released = 1, pressed = 0.
    if (gpiod_line_request_input_flags(
            button, "sos_button",
            GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP) < 0)
        goto error;

    // Reset the button state and wait for a stable release
    previous_value = 1;
    stable_count = 0;
    armed = 0;

    return 0;

error:
    // Release resources if initialization fails
    perror("SOS button init");
    sos_button_close();
    return -1;
}


// Check for a new button press.
// Return 1 on press, 0 if no new press, -1 on error.
int sos_button_poll(void)
{
    // Read current GPIO value
    int value = gpiod_line_get_value(button);

    if (value < 0)
        return -1;

    // Count consecutive matching readings for debounce
    if (value == previous_value)
    {
        if (stable_count < DEBOUNCE_SAMPLES)
            stable_count++;
    }
    else
    {
        // Restart the count when the value changes
        previous_value = value;
        stable_count = 1;
    }

    // Handle only stable input
    if (stable_count >= DEBOUNCE_SAMPLES)
    {
        if (value == 1)
        {
            // Button released and ready for a new press
            armed = 1;
        }
        else if (armed == 1)
        {
            // Return one event per button press
            armed = 0;
            return 1;
        }
    }

    return 0;
}
