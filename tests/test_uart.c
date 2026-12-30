#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/select.h>
#include "uart.h"

// Test UART communication using a loopback connection
int main(int argc, char *argv[])
{
    int fd;
    int result;

    char message[] = "Hello RescueLink\n";
    char buffer[64];

    size_t received = 0;             // Total received bytes
    size_t length = strlen(message); // Expected message size
    ssize_t bytes;                   // Read/write result

    fd_set readfds;
    struct timeval timeout;

    // Check the device argument
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <device>\n", argv[0]);
        return 1;
    }

    // Open and configure the UART device
    fd = uart_open(argv[1]);

    if (fd < 0)
    {
        return 1;
    }

    printf("UART ready\n");

    // Send the test message
    bytes = write(fd, message, length);

    // Check that all bytes were written
    if (bytes != (ssize_t)length)
    {
        fprintf(stderr, "UART write failed\n");
        close(fd);
        return 1;
    }

    printf("Sent: %s", message);

    // Continue reading until the complete message is received
    while (received < length)
    {
        // Monitor the UART file descriptor
        FD_ZERO(&readfds);
        FD_SET(fd, &readfds);

        // Wait up to two seconds for incoming data
        timeout.tv_sec = 2;
        timeout.tv_usec = 0;

        result = select(fd + 1, &readfds,
                        NULL, NULL, &timeout);

        if (result <= 0)
        {
            fprintf(stderr, "UART timeout or error\n");
            close(fd);
            return 1;
        }

        // Read the remaining expected bytes
        bytes = read(fd, buffer + received,
                     length - received);

        if (bytes <= 0)
        {
            fprintf(stderr, "UART read failed\n");
            close(fd);
            return 1;
        }

        // Update total received bytes
        received += bytes;
    }

    // Terminate the received string
    buffer[received] = '\0';

    printf("Received: %s", buffer);

    // Compare sent and received messages
    if (strcmp(message, buffer) != 0)
    {
        fprintf(stderr, "Loopback test FAILED\n");
        close(fd);
        return 1;
    }

    printf("Loopback test PASSED\n");

    // Close UART device
    close(fd);

    return 0;
}
