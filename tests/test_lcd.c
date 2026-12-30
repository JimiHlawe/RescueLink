#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>

#define LCD_DEVICE "/dev/i2c-1"
#define LCD_ADDRESS 0x3E


// Send a command or character through I2C
void lcd_send(int fd, unsigned char control, unsigned char value)
{
    unsigned char buffer[2] = {control, value};

    if (write(fd, buffer, 2) != 2) {
        fprintf(stderr, "LCD write failed\n");
        close(fd);
        exit(1);
    }

    usleep(5000);
}


// Send an LCD command
void lcd_command(int fd, unsigned char command)
{
    lcd_send(fd, 0x80, command);
}


// Display text one character at a time
void lcd_print(int fd, const char *text)
{
    while (*text) {
        lcd_send(fd, 0x40, *text);
        text++;
    }
}


// Test the LCD directly through I2C
int main(void)
{
    // Open the I2C device
    int fd = open(LCD_DEVICE, O_RDWR);

    if (fd < 0) {
        perror("open LCD");
        return 1;
    }

    // Select the LCD I2C address
    if (ioctl(fd, I2C_SLAVE, LCD_ADDRESS) < 0) {
        perror("ioctl");
        close(fd);
        return 1;
    }

    // Wait for LCD initialization
    usleep(50000);

    // Configure the display
    lcd_command(fd, 0x28); // Two lines
    lcd_command(fd, 0x0C); // Display on
    lcd_command(fd, 0x01); // Clear display
    lcd_command(fd, 0x06); // Move cursor right

    // Display text on the first line
    lcd_command(fd, 0x80);
    lcd_print(fd, "RescueLink");

    // Display text on the second line
    lcd_command(fd, 0xC0);
    lcd_print(fd, "LCD Ready");

    printf("LCD test completed\n");

    // Close I2C device
    close(fd);

    return 0;
}
