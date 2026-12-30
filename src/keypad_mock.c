#include <stdio.h>
#include <errno.h>       // Error codes
#include <sys/select.h>  // Check input readiness
#include "keypad.h"

// Mock keypad using the VM terminal keyboard
static FILE *keyboard;


// Open the terminal keyboard.
// Return 0 on success, -1 on error.
int keypad_init(void)
{
    // Read from the terminal instead of communication stdin
    keyboard = fopen("/dev/tty", "r");

    if (keyboard == NULL)
    {
        perror("fopen keyboard");
        return -1;
    }

    // Disable standard I/O buffering for keyboard input
    setvbuf(keyboard, NULL, _IONBF, 0);

    return 0;
}


// Wait for keyboard input
int keypad_read(void)
{
    char input[32];

    // Read a line from the terminal
    if (fgets(input, sizeof(input), keyboard) == NULL)
    {
        // Exit the station if input ends
        if (feof(keyboard))
            return 'q';

        perror("Keyboard read");
        return -1;
    }

    // Return the first character
    return input[0];
}


// Check if keyboard input is ready without waiting in select
int keypad_poll(void)
{
    // Get the keyboard file descriptor
    int fd = fileno(keyboard);

    fd_set readfds;

    // Zero timeout makes select return immediately
    struct timeval timeout = {0, 0};

    // Monitor the keyboard file descriptor
    FD_ZERO(&readfds);
    FD_SET(fd, &readfds);

    int result = select(fd + 1, &readfds,
                        NULL, NULL, &timeout);

    // Handle select errors
    if (result < 0)
    {
        if (errno == EINTR)
            return 0;

        perror("select keyboard");
        return -1;
    }

    // No input available
    if (result == 0)
        return 0;

    // Read the available keyboard input
    return keypad_read();
}


// Close the terminal keyboard
void keypad_close(void)
{
    if (keyboard != NULL)
    {
        fclose(keyboard);
        keyboard = NULL;
    }
}
