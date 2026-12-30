#include <stdio.h>
#include <unistd.h>
#include <gpiod.h>

// Test the keypad directly through GPIO
int main(void)
{
    struct gpiod_chip *chip;
    struct gpiod_line *rows[2];
    struct gpiod_line *cols[2];

    // Keypad GPIO pin numbers
    int row_pins[2] = {22, 23};
    int col_pins[2] = {17, 27};

    // Previous value of each button
    int previous[2][2] = {{1, 1}, {1, 1}};
    int value;

    // Open the GPIO chip
    chip = gpiod_chip_open("/dev/gpiochip0");

    if (chip == NULL) {
        perror("GPIO chip");
        return 1;
    }

    // Get and configure the GPIO lines
    for (int i = 0; i < 2; i++) {
        rows[i] = gpiod_chip_get_line(chip, row_pins[i]);
        cols[i] = gpiod_chip_get_line(chip, col_pins[i]);

        if (rows[i] == NULL || cols[i] == NULL)
            goto error;

        // Configure rows as open-drain outputs
        if (gpiod_line_request_output_flags(
                rows[i], "keypad",
                GPIOD_LINE_REQUEST_FLAG_OPEN_DRAIN, 1) < 0)
            goto error;

        // Configure columns as inputs with pull-up
        if (gpiod_line_request_input_flags(
                cols[i], "keypad",
                GPIOD_LINE_REQUEST_FLAG_BIAS_PULL_UP) < 0)
            goto error;
    }

    printf("Keypad test started\n");
    printf("Press any button...\n");

    while (1) {

        // Scan one row at a time
        for (int r = 0; r < 2; r++) {

            // Activate the current row
            if (gpiod_line_set_value(rows[r], 0) < 0)
                goto error;

            // Allow GPIO signals to settle
            usleep(1000);

            // Read each column
            for (int c = 0; c < 2; c++) {

                value = gpiod_line_get_value(cols[c]);

                if (value < 0)
                    goto error;

                // Detect a new button press
                if (value == 0 && previous[r][c] == 1) {
                    printf("Pressed: R%d L%d\n", r + 1, c + 1);
                }

                // Save current value for the next scan
                previous[r][c] = value;
            }

            // Deactivate the current row
            if (gpiod_line_set_value(rows[r], 1) < 0)
                goto error;
        }

        // Small delay between scans
        usleep(50000);
    }

error:
    perror("GPIO error");
    gpiod_chip_close(chip);
    return 1;
}
