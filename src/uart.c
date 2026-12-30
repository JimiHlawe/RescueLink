#include <stdio.h>
#include <unistd.h>  // close
#include <fcntl.h>   // open and fcntl
#include <termios.h> // UART configuration
#include "uart.h"


// Open and configure the UART device.
// Return the file descriptor or -1 on error.
int uart_open(const char *device)
{
    int fd;                 // UART file descriptor
    struct termios options; // UART settings

    // Open UART for reading and writing.
    // O_NOCTTY: do not use UART as the controlling terminal.
    // O_NONBLOCK: open without waiting.
    fd = open(device, O_RDWR | O_NOCTTY | O_NONBLOCK);

    if (fd < 0)
    {
        perror("open UART");
        return -1;
    }

    // Get current UART settings
    if (tcgetattr(fd, &options) != 0)
    {
        perror("tcgetattr");
        close(fd);
        return -1;
    }

    // Enable raw mode without terminal input processing
    cfmakeraw(&options);

    // Set input and output baud rate to 9600
    cfsetispeed(&options, B9600);
    cfsetospeed(&options, B9600);

    // Set 8 data bits, no parity and 1 stop bit (8N1)
    options.c_cflag &= ~CSIZE;
    options.c_cflag |= CS8;
    options.c_cflag &= ~PARENB;
    options.c_cflag &= ~CSTOPB;

    // Enable receiver and ignore modem control signals
    options.c_cflag |= CREAD | CLOCAL;

    // Disable hardware flow control
    options.c_cflag &= ~CRTSCTS;

    // Disable software flow control
    options.c_iflag &= ~(IXON | IXOFF | IXANY);

    // Wait for at least one byte without a UART read timeout
    options.c_cc[VMIN] = 1;
    options.c_cc[VTIME] = 0;

    // Apply UART settings immediately
    if (tcsetattr(fd, TCSANOW, &options) != 0)
    {
        perror("tcsetattr");
        close(fd);
        return -1;
    }

    // Disable non-blocking mode
    if (fcntl(fd, F_SETFL, 0) < 0)
    {
        perror("fcntl");
        close(fd);
        return -1;
    }

    // Clear old data from input and output queues
    if (tcflush(fd, TCIOFLUSH) != 0)
    {
        perror("tcflush");
        close(fd);
        return -1;
    }

    // Return the configured UART file descriptor
    return fd;
}
