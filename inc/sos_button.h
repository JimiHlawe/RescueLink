#ifndef SOS_BUTTON_H
#define SOS_BUTTON_H

// Initialize the physical SOS button
int sos_button_init(void);

// Check for a new button press
int sos_button_poll(void);

// Release button GPIO resources
void sos_button_close(void);

#endif
