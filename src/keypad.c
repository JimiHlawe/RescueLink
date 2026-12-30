#include <stdio.h>
#include <unistd.h> // usleep
#include <gpiod.h>  // GPIO operations
#include "keypad.h"

#define DEBOUNCE_SAMPLES 3 // Required stable readings

// GPIO chip and keypad lines
static struct gpiod_chip *chip;
static struct gpiod_line *rows[2];
static struct gpiod_line *cols[2];

// GPIO pin numbers
static int row_pins[2] = {22, 23};
static int col_pins[2] = {17, 27};

// 2x2 keypad button mapping
static char keys[2][2] = {
    {'-', '+'},
    {'b', 'o'}
};

// Debounce and repeated press control
static int locked = 0;       // Wait for button release
static int previous_key = 0; // Previous scanned key
static int stable_count = 0; // Number of stable readings


// Release GPIO resources
void keypad_close(void)
{
    if (chip != NULL)
    {
        gpiod_chip_close(chip);
        chip = NULL;
    }
}


// Initialize the keypad.
// Return 0 on success, -1 on error.
int keypad_init(void)
{
    // Open the GPIO chip
    chip = gpiod_chip_open("/dev/gpiochip0");

    if (chip == NULL)
    {
        perror("GPIO chip");
        return -1;
    }

    // Configure both rows and columns
    for (int i = 0; i < 2; i++)
    {
        rows[i] = gpiod_chip_get_line(chip, row_pins[i]);
        cols[i] = gpiod_chip_get_line(chip, col_pins[i]);

        if (rows[i] == NULL || cols[i] == NULL)
            goto error;

        // Configure rows as open-drain outputs.
        // Initial value 1 releases the row.
        if (gpiod_line_request_output_flags(
                rows[i], "keypad",
                GPIOD_LINE_REQUEST_FLAG_OPEN_DRAIN |
                GPIOD_LINE_REQUEST_FLAG_BIAS_DISABLE, 1) < 0)
            goto error;

        // Configure columns as inputs with pull-up
        if (gpiod_line_request_input_flags(
                cols[i], "keypad",
                GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP) < 0)
            goto error;
    }

    // Reset the debounce state
    locked = 0;
    previous_key = 0;
    stable_count = 0;

    return 0;

error:
    // Release resources if initialization fails
    perror("Keypad init");
    keypad_close();
    return -1;
}


// Scan all four buttons.
// Return key, 0 if none, -1 on error, -2 for multiple buttons.
static int scan_keypad(void)
{
    int value;     // Current GPIO value
    int key = 0;   // Detected key
    int count = 0; // Number of pressed buttons

    // Scan one row at a time
    for (int r = 0; r < 2; r++)
    {
        // Activate current row by setting it low
        if (gpiod_line_set_value(rows[r], 0) < 0)
            return -1;

        // Allow GPIO signals to settle
        usleep(1000);

        // Read both columns
        for (int c = 0; c < 2; c++)
        {
            value = gpiod_line_get_value(cols[c]);

            if (value < 0)
                return -1;

            // A low column means the button is pressed
            if (value == 0)
            {
                key = keys[r][c];
                count++;
            }
        }

        // Deactivate the current row
        if (gpiod_line_set_value(rows[r], 1) < 0)
            return -1;
    }

    // Reject multiple buttons
    if (count > 1)
        return -2;

    return key;
}


// Check for a new button press.
// Return key, 0 if no new press, -1 on error.
int keypad_poll(void)
{
    int key = scan_keypad();

    if (key == -1)
        return -1;

    // Count consecutive matching readings for debounce
    if (key == previous_key)
    {
        if (stable_count < DEBOUNCE_SAMPLES)
            stable_count++;
    }
    else
    {
        // Start counting again when the reading changes
        previous_key = key;
        stable_count = 1;
    }

    // Handle only stable input
    if (stable_count >= DEBOUNCE_SAMPLES)
    {
        if (key == 0)
        {
            // All buttons released, allow a new press
            locked = 0;
        }
        else if (key == -2)
        {
            // Block input until multiple buttons are released
            locked = 1;
        }
        else if (locked == 0)
        {
            // Return the key once per press
            locked = 1;
            return key;
        }
    }

    // No new button press
    return 0;
}


// Block until a new button press or error occurs
int keypad_read(void)
{
    int key;

    while (1)
    {
        key = keypad_poll();

        if (key != 0)
            return key;

        // Short delay between checks
        usleep(3000);
    }
}
