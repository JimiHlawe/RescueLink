#include <stdio.h>
#include <unistd.h> // dup2, close, execvp
#include "uart.h"


// Run a program with stdin and stdout connected to UART
int main(int argc, char *argv[])
{
    int fd; // UART file descriptor

    // Require a UART device and a program to execute
    if (argc < 3)
    {
        fprintf(stderr,
                "Usage: %s <device> <program>\n",
                argv[0]);

        return 1;
    }

    // Open and configure the UART device from argv[1]
    fd = uart_open(argv[1]);

    if (fd < 0)
    {
        return 1;
    }

    // Redirect stdin to receive data from UART
    if (dup2(fd, STDIN_FILENO) < 0)
    {
        perror("dup2 stdin");
        close(fd);
        return 1;
    }

    // Redirect stdout to send data through UART
    if (dup2(fd, STDOUT_FILENO) < 0)
    {
        perror("dup2 stdout");
        close(fd);
        return 1;
    }

    // Close the original file descriptor.
    // stdin and stdout remain connected to UART.
    if (fd != STDIN_FILENO && fd != STDOUT_FILENO)
    {
        close(fd);
    }

    // stderr remains available for debug messages
    fprintf(stderr, "UART connected: %s\n", argv[1]);

    // Replace this program with the requested program.
    // The process keeps its PID and redirected stdin/stdout.
    execvp(argv[2], &argv[2]);

    // execvp returns only if the execution fails
    perror("execvp");

    return 1;
}
