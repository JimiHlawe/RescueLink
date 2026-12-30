#include "lcd.h"

#ifdef RESCUELINK_RPI

#include <stdio.h>
#include <unistd.h>       // write, close, usleep
#include <fcntl.h>        // open
#include <sys/ioctl.h>    // ioctl
#include <linux/i2c-dev.h> // I2C device configuration

#define LCD_DEVICE "/dev/i2c-1" // I2C bus
#define LCD_ADDRESS 0x3E        // LCD I2C address
#define LCD_COLUMNS 16         // Characters per line

static int lcd_fd = -1; // LCD file descriptor


// Send a command or character to the LCD.
// Return 0 on success, -1 on error.
static int lcd_send(unsigned char control, unsigned char value)
{
    // First byte: control, second byte: command or character
    unsigned char buffer[2] = {control, value};

    // Check if the LCD is initialized
    if (lcd_fd < 0)
        return -1;

    // Send both bytes through I2C
    if (write(lcd_fd, buffer, 2) != 2)
    {
        fprintf(stderr, "LCD write failed\n");
        lcd_close();
        return -1;
    }

    // Allow the LCD to process the data
    usleep(5000);

    return 0;
}


// Initialize the LCD.
// Return 0 on success, -1 on error.
int lcd_init(void)
{
    // Open the I2C device
    lcd_fd = open(LCD_DEVICE, O_RDWR);

    if (lcd_fd < 0)
    {
        perror("open LCD");
        return -1;
    }

    // Select the LCD slave address on the I2C bus
    if (ioctl(lcd_fd, I2C_SLAVE, LCD_ADDRESS) < 0)
    {
        perror("ioctl LCD");
        lcd_close();
        return -1;
    }

    // Wait for the LCD to become ready
    usleep(50000);

    // 0x80: Send a command
    // 0x28: Configure two-line display
    // 0x0C: Display on, cursor off
    // 0x01: Clear display
    // 0x06: Move cursor forward after each character
    if (lcd_send(0x80, 0x28) != 0 ||
        lcd_send(0x80, 0x0C) != 0 ||
        lcd_send(0x80, 0x01) != 0 ||
        lcd_send(0x80, 0x06) != 0)
    {
        return -1;
    }

    return 0;
}


// Write one line and fill unused columns with spaces
static int lcd_write_line(unsigned char position, const char *text)
{
    int i;
    unsigned char c;

    // Set the cursor position
    if (lcd_send(0x80, position) != 0)
        return -1;

    // Write up to 16 characters
    for (i = 0; i < LCD_COLUMNS; i++)
    {
        // Use spaces after the end of the text
        c = ' ';

        if (*text)
            c = *text++;

        // 0x40 indicates character data
        if (lcd_send(0x40, c) != 0)
            return -1;
    }

    return 0;
}


// Display text on both LCD lines
void lcd_show(const char *line1, const char *line2)
{
    if (lcd_fd < 0)
        return;

    // First line starts at position 0x80
    if (lcd_write_line(0x80, line1) != 0)
        return;

    // Second line starts at position 0xC0
    lcd_write_line(0xC0, line2);
}


// Close the LCD device
void lcd_close(void)
{
    if (lcd_fd >= 0)
    {
        close(lcd_fd);
        lcd_fd = -1;
    }
}

#else

// Mock implementation for the VM without a physical LCD

int lcd_init(void)
{
    return 0;
}


void lcd_show(const char *line1, const char *line2)
{
    // Ignore text because there is no physical LCD
    (void)line1;
    (void)line2;
}


void lcd_close(void)
{
    // No LCD resources to release
}

#endif
