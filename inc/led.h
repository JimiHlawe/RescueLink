#ifndef LED_H
#define LED_H

// LED states
#define LED_OFF 0
#define LED_ON 1

// Initialize the LED
int led_init(void);

// Change LED state
int led_set(int value);

// Release LED resources
void led_close(void);

#endif
