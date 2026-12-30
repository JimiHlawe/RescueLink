#ifndef KEYPAD_H
#define KEYPAD_H

// Initialize the keypad
int keypad_init(void);

// Wait for a button press
int keypad_read(void);

// Check for a new button press
int keypad_poll(void);

// Release keypad resources
void keypad_close(void);

#endif
