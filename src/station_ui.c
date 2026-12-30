#include <stdio.h>
#include <unistd.h>  // usleep
#include <time.h>    // Time measurement
#include "protocol.h"
#include "storage.h"
#include "communication.h"
#include "keypad.h"
#include "lcd.h"
#include "led.h"
#include "station_ui.h"
#include "sos.h"

// Physical SOS button is available on Raspberry Pi
#ifdef RESCUELINK_RPI
#include "sos_button.h"
#endif

#ifndef AUTO_RETRY_SECONDS
#define AUTO_RETRY_SECONDS 60  // Seconds between retry cycles
#endif

#define DEFAULT_PEOPLE 1
#define MAX_PEOPLE 99

#define MENU_TYPE 0       // Emergency type menu
#define MENU_PEOPLE 1     // Number of people menu

#define INPUT_REFRESH 256 // Special event to refresh the menu

// Track available input devices
static int keypad_ready = 0;

#ifdef RESCUELINK_RPI
static int sos_ready = 0;
#endif


// Initialize each input device independently
static int input_init(void)
{
    keypad_ready = (keypad_init() == 0);

    if (!keypad_ready)
        fprintf(stderr, "Keypad unavailable\n");

#ifdef RESCUELINK_RPI
    sos_ready = (sos_button_init() == 0);

    if (!sos_ready)
        fprintf(stderr, "SOS button unavailable\n");

    // Stop only if both input devices failed
    if (!keypad_ready && !sos_ready)
        return -1;
#else
    // VM version requires the mock keypad
    if (!keypad_ready)
        return -1;
#endif

    return 0;
}


// Release only initialized input devices
static void input_close(void)
{
#ifdef RESCUELINK_RPI
    if (sos_ready)
    {
        sos_button_close();
        sos_ready = 0;
    }
#endif

    if (keypad_ready)
    {
        keypad_close();
        keypad_ready = 0;
    }
}


// Check input devices once without waiting for a button press
static int input_poll(void)
{
#ifdef RESCUELINK_RPI
    int sos = 0;
    int key = 0;
    int changed = 0; // Input device failure flag

    // Check the SOS button if available
    if (sos_ready)
    {
        sos = sos_button_poll();

        if (sos < 0)
        {
            fprintf(stderr, "SOS button read failed\n");

            // Disable the failed SOS button
            sos_button_close();
            sos_ready = 0;
            sos = 0;
            changed = 1;
        }
    }

    // Check the keypad if available
    if (keypad_ready)
    {
        key = keypad_poll();

        if (key < 0)
        {
            fprintf(stderr, "Keypad read failed\n");

            // Disable the failed keypad
            keypad_close();
            keypad_ready = 0;
            key = 0;
            changed = 1;
        }
    }

    // Stop only if both devices are unavailable
    if (!keypad_ready && !sos_ready)
        return -1;

    // Give priority to the SOS button
    if (sos == 1)
        return 's';

    if (key != 0)
        return key;

    // Refresh the menu after an input device failure
    if (changed)
        return INPUT_REFRESH;

    // No input available
    return 0;
#else
    return keypad_poll();
#endif
}


// Wait until an input event occurs
static int input_read(void)
{
#ifdef RESCUELINK_RPI
    int key;

    while (1)
    {
        key = input_poll();

        if (key != 0)
            return key;

        // Short delay between input checks
        usleep(3000);
    }
#else
    return keypad_read();
#endif
}


// Get monotonic time in milliseconds
static long long retry_time_ms(void)
{
    struct timespec now;

    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
    {
        perror("clock_gettime");
        return -1;
    }

    // Convert seconds and nanoseconds to milliseconds
    return (long long)now.tv_sec * 1000 +
           now.tv_nsec / 1000000;
}


// Display a countdown before the next automatic retry
static int wait_pending_retry(void)
{
    long long start = retry_time_ms();
    int previous = -1; // Force the first LCD update

    if (start < 0)
        return -1;

    fprintf(stderr, "Automatic retry in %d seconds\n",
            AUTO_RETRY_SECONDS);

    while (1)
    {
        long long now = retry_time_ms();

        if (now < 0)
            return -1;

        // Calculate remaining time in milliseconds
        long long remaining =
            (long long)AUTO_RETRY_SECONDS * 1000 -
            (now - start);

        // Retry when the countdown ends
        if (remaining <= 0)
        {
            fprintf(stderr, "Automatic retry started\n");
            return 'o';
        }

        // Convert milliseconds to seconds, rounded up
        int seconds = (int)((remaining + 999) / 1000);

        // Update the LCD only when the seconds change
        if (seconds != previous)
        {
            char text[17]; // 16 LCD characters and '\0'

            snprintf(text, sizeof(text),
                     "Retry in %ds", seconds);

            lcd_show("Pending SOS", text);

            previous = seconds;
        }

        // Allow manual retry during the countdown
        int key = input_poll();

        if (key < 0 || key == 'q')
            return key;

        if (key == 'o' || key == 's')
        {
            fprintf(stderr, "Manual retry requested\n");
            return key;
        }

        // Short delay between input checks
        usleep(3000);
    }
}


// Display the current menu or pending message
static void show_menu(int pending,
                      const Message *pending_message,
                      int menu,
                      int emergency_type,
                      int people)
{
    // Display information about an existing pending SOS
    if (pending == 1)
    {
        led_set(LED_ON);

        fprintf(stderr, "\nLCD: Pending SOS\n");

        fprintf(stderr, "Message ID: %u\n",
                pending_message->id);

        fprintf(stderr, "Emergency Type: %s\n",
                emergency_type_name(
                    pending_message->emergency_type));

        fprintf(stderr, "People: %d\n",
                pending_message->people);

        if (keypad_ready)
            fprintf(stderr, "OK : Retry\n");
    }

    // Allow SOS without the keypad
    else if (!keypad_ready)
    {
        led_set(LED_OFF);

        lcd_show("Keypad offline", "Press SOS");

        fprintf(stderr, "\nKeypad offline - use SOS button\n");

        fprintf(stderr, "Emergency Type: %s\n",
                emergency_type_name(emergency_type));

        fprintf(stderr, "People: %d\n", people);
    }

    // Emergency type selection
    else if (menu == MENU_TYPE)
    {
        led_set(LED_OFF);

        lcd_show("Emergency Type",
                 emergency_type_name(emergency_type));

        fprintf(stderr, "\nLCD: Emergency Type\n");

        fprintf(stderr, "LCD: %s\n",
                emergency_type_name(emergency_type));

        fprintf(stderr, "+ / - : Select type\n");
        fprintf(stderr, "BACK (b) : Reset type\n");
        fprintf(stderr, "OK (o) : Next\n");
    }

    // Number of people selection
    else
    {
        char people_text[17];

        // Create the text for the LCD
        snprintf(people_text, sizeof(people_text),
                 "People: %d", people);

        led_set(LED_OFF);

        lcd_show("Number of People", people_text);

        fprintf(stderr, "\nLCD: Number of People\n");
        fprintf(stderr, "LCD: People: %d\n", people);

        fprintf(stderr, "+ / - : Change people\n");
        fprintf(stderr, "BACK (b) : Select type\n");
        fprintf(stderr, "OK (o) : Send SOS\n");
    }

    // Display available controls for each platform
#ifdef RESCUELINK_RPI
    if (sos_ready)
        fprintf(stderr, "SOS button : Send SOS or retry\n");
#else
    fprintf(stderr, "s : SOS\n");
    fprintf(stderr, "q : Quit\n");
#endif
}


// Main user interface loop.
// Return 0 on normal exit, 1 on error.
int station_ui_run(void)
{
    int input;    // User input
    int result;   // SOS process result
    int pending;  // Pending message result

    Message pending_message;

    // Default menu values
    int people = DEFAULT_PEOPLE;
    int emergency_type = EMERGENCY_GENERAL;
    int menu = MENU_TYPE;

    // Initialize the input devices
    if (input_init() != 0)
        return 1;

    // Check for a pending message from a previous run
    pending = load_pending(&pending_message);

    if (pending < 0)
    {
        input_close();
        return 1;
    }

    // Recover an unconfirmed SOS after startup
    if (pending == 1)
    {
        fprintf(stderr, "Recovering pending SOS\n");

        if (run_sos(pending_message.people,
                    pending_message.emergency_type) < 0)
        {
            input_close();
            return 1;
        }
    }

    // Main menu loop
    while (1)
    {
        // Check if a pending message still exists
        pending = load_pending(&pending_message);

        if (pending < 0)
        {
            input_close();
            return 1;
        }

        // Display the current station menu
        show_menu(pending, &pending_message,
                  menu, emergency_type, people);

        // Wait for input or automatic retry
        input = pending == 1 ?
                wait_pending_retry() : input_read();

        if (input < 0)
        {
            fprintf(stderr, "Input read failed\n");
            input_close();
            return 1;
        }

        // Redraw the menu after a device failure
        if (input == INPUT_REFRESH)
            continue;

        // Exit the VM version
        if (input == 'q')
        {
            break;
        }

        // Send a new SOS or retry a pending one
        else if (input == 's' ||
                 (input == 'o' &&
                  (pending == 1 || menu == MENU_PEOPLE)))
        {
            if (pending == 1)
            {
                // Retry the saved message
                result = run_sos(
                    pending_message.people,
                    pending_message.emergency_type);
            }
            else
            {
                // Send SOS using the selected menu values
                result = run_sos(people, emergency_type);
            }

            // Stop on thread errors
            if (result < 0)
            {
                input_close();
                return 1;
            }

            // Reset the menu after confirmation
            if (result == 0)
            {
                people = DEFAULT_PEOPLE;
                emergency_type = EMERGENCY_GENERAL;
                menu = MENU_TYPE;
            }
        }

        // Do not create a new SOS while another is pending
        else if (pending == 1)
        {
            fprintf(stderr,
                    "Pending SOS must be confirmed first\n");
        }

        // Move to the number of people menu
        else if (input == 'o')
        {
            menu = MENU_PEOPLE;
        }

        // Return to the previous menu or reset emergency type
        else if (input == 'b')
        {
            if (menu == MENU_PEOPLE)
                menu = MENU_TYPE;
            else
                emergency_type = EMERGENCY_GENERAL;
        }

        // Increase the selected value
        else if (input == '+')
        {
            if (menu == MENU_TYPE)
            {
                emergency_type++;

                // Return to the first type after the last type
                if (emergency_type == EMERGENCY_COUNT)
                    emergency_type = EMERGENCY_GENERAL;
            }
            else if (people < MAX_PEOPLE)
            {
                people++;
            }
        }

        // Decrease the selected value
        else if (input == '-')
        {
            if (menu == MENU_TYPE)
            {
                emergency_type--;

                // Return to the last type after the first type
                if (emergency_type < 0)
                    emergency_type = EMERGENCY_COUNT - 1;
            }
            else if (people > 1)
            {
                people--;
            }
        }
        else
        {
            fprintf(stderr, "Invalid command\n");
        }
    }

    // Release input resources before exiting
    input_close();

    return 0;
}
