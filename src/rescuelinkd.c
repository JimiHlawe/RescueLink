#include <stdio.h>
#include "gps_module.h"
#include "lcd.h"
#include "led.h"
#include "station_ui.h"
#include "sos.h"


// Emergency Station main program
int main(void)
{
    int gps_started; // GPS thread initialization result
    int result;      // User interface result

    fprintf(stderr, "RescueLink - Emergency Station\n");

    // Initialize the LCD, continue if unavailable
    if (lcd_init() != 0)
    {
        fprintf(stderr, "Continuing without LCD\n");
    }

    // Initialize the LED, continue if unavailable
    if (led_init() != 0)
    {
        fprintf(stderr, "Continuing without LED\n");
    }

    // Display the startup screen
    lcd_show("RescueLink", "Starting...");

    // Start the GPS thread
    gps_started = (gps_start() == 0);

    // Allow SOS messages even without GPS
    if (!gps_started)
    {
        fprintf(stderr, "Continuing without GPS\n");
    }

    // Run the emergency station user interface
    result = station_ui_run();

    // Release LED and LCD resources
    led_close();
    lcd_close();

    // Stop GPS only if initialization succeeded
    if (gps_started)
    {
        gps_stop();
    }

    // Release SOS resources
    sos_close();

    fprintf(stderr, "Emergency Station stopped\n");

    return result;
}
