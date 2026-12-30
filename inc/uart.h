#ifndef UART_H
#define UART_H

// Open and configure a UART device
// Return the file descriptor or -1 on error
int uart_open(const char *device);

#endif
