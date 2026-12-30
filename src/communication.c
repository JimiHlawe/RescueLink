#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <sys/select.h>
#include <time.h>
#include <math.h>
#include "communication.h"

#define ACK_TIMEOUT 3
#define MAX_MESSAGE_SIZE 128
#define MAX_PEOPLE 99

const char *emergency_type_name(int type)
{
    switch (type)
    {
        case EMERGENCY_GENERAL: return "General";
        case EMERGENCY_MEDICAL: return "Medical";
        case EMERGENCY_FIRE: return "Fire";
        case EMERGENCY_POLICE: return "Police";
        case EMERGENCY_RESCUE: return "Rescue";
        default: return "Unknown";
    }
}

int send_sos(Message msg)
{
    if (printf("%d %u %d %d %f %f %d\n",
               msg.type,
               msg.id,
               msg.people,
               msg.gps_valid,
               msg.latitude,
               msg.longitude,
               msg.emergency_type) < 0 ||
        fflush(stdout) != 0)
    {
        fprintf(stderr, "Error sending SOS\n");
        return 1;
    }

    return 0;
}

int receive_message(Message *msg)
{
    char buffer[MAX_MESSAGE_SIZE];
    char extra;
    size_t length = 0;
    int overflow = 0;
    int ch;

    // Read one character at a time
    while ((ch = fgetc(stdin)) != EOF)
    {
        // End of message
        if (ch == '\n')
        {
            buffer[length] = '\0';

            // Check message format and values
            if (!overflow &&
                sscanf(buffer, "%d %u %d %d %lf %lf %d %c",
                       &msg->type,
                       &msg->id,
                       &msg->people,
                       &msg->gps_valid,
                       &msg->latitude,
                       &msg->longitude,
                       &msg->emergency_type,
                       &extra) == 7 &&
                msg->emergency_type >= 0 &&
                msg->emergency_type < EMERGENCY_COUNT &&
                msg->type == MSG_SOS &&
                msg->id > 0 &&
                msg->people >= 1 &&
                msg->people <= MAX_PEOPLE &&
                (msg->gps_valid == 0 ||
                 msg->gps_valid == 1) &&
                isfinite(msg->latitude) &&
                isfinite(msg->longitude) &&
                (!msg->gps_valid ||
                 (msg->latitude >= -90.0 &&
                  msg->latitude <= 90.0 &&
                  msg->longitude >= -180.0 &&
                  msg->longitude <= 180.0)))
            {
                return 1;
            }

            // Ignore invalid message
            fprintf(stderr, "Invalid SOS ignored\n");

            // Prepare for the next message
            length = 0;
            overflow = 0;
        }
        else if (ch == '\0')
        {
            // Reject unexpected null character
            overflow = 1;
        }
        else if (length < sizeof(buffer) - 1)
        {
            buffer[length] = (char)ch;
            length++;
        }
        else
        {
            // Reject messages that are too long
            overflow = 1;
        }
    }

    // Check for a reading error
    if (ferror(stdin))
    {
        perror("fgetc");
        return -1;
    }

    // Connection closed
    return 0;
}

int send_ack(unsigned int id)
{
    if (printf("%d %u\n", MSG_ACK, id) < 0 ||
        fflush(stdout) != 0)
    {
        fprintf(stderr, "Error sending ACK\n");
        return 1;
    }

    return 0;
}

static long long current_time_ms(void)
{
    struct timespec now;

    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
    {
        perror("clock_gettime");
        return -1;
    }

    return (long long)now.tv_sec * 1000 +
           now.tv_nsec / 1000000;
}

int wait_for_ack(unsigned int id)
{
    Message ack = {0};
    char buffer[64];
    char ch;
    char extra;
    size_t length = 0;
    int overflow = 0;

    long long start = current_time_ms();

    if (start < 0)
    {
        return -1;
    }

    while (1)
    {
        fd_set readfds;
        struct timeval timeout;

        long long now = current_time_ms();

        if (now < 0)
        {
            return -1;
        }

        long long remaining =
            ACK_TIMEOUT * 1000 - (now - start);

        if (remaining <= 0)
        {
            return 0;
        }

        timeout.tv_sec = remaining / 1000;
        timeout.tv_usec = (remaining % 1000) * 1000;

        FD_ZERO(&readfds);
        FD_SET(STDIN_FILENO, &readfds);

        int result = select(STDIN_FILENO + 1,
                            &readfds,
                            NULL,
                            NULL,
                            &timeout);

        if (result == 0)
        {
            return 0;
        }

        if (result < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            perror("select");
            return -1;
        }

        ssize_t bytes = read(STDIN_FILENO, &ch, 1);

        if (bytes < 0)
        {
            perror("read");
            return -1;
        }

        if (bytes == 0)
        {
            fprintf(stderr, "ACK connection closed\n");
            return -1;
        }

        if (ch == '\n')
        {
            buffer[length] = '\0';

            if (!overflow &&
                sscanf(buffer, "%d %u %c",
                       &ack.type, &ack.id, &extra) == 2 &&
                ack.type == MSG_ACK &&
                ack.id == id)
            {
                return 1;
            }

            fprintf(stderr, "Incorrect ACK ignored\n");

            length = 0;
            overflow = 0;
        }
        else if (length < sizeof(buffer) - 1)
        {
            buffer[length] = ch;
            length++;
        }
        else
        {
            overflow = 1;
        }
    }
}
