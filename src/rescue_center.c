#include <stdio.h>
#include "protocol.h"
#include "storage.h"
#include "communication.h"


// Control Center main program
int main(void)
{
    Message msg; // Received SOS message
    int result;  // Message receiving result

    fprintf(stderr, "RescueLink - Control Center\n");

    // Continuously wait for incoming messages
    while (1)
    {
        fprintf(stderr, "Waiting for message...\n");

        // Receive and validate an SOS message
        result = receive_message(&msg);

        // Stop if the input stream ends
        if (result == 0)
        {
            fprintf(stderr, "Connection closed\n");
            break;
        }

        // Stop on communication error
        if (result < 0)
        {
            return 1;
        }

        // Additional check for the expected message type
        if (msg.type != MSG_SOS)
        {
            fprintf(stderr, "Unknown message type\n");
            continue;
        }

        // Print message information to stderr
        fprintf(stderr, "SOS received\n");
        fprintf(stderr, "Message ID: %u\n", msg.id);

        fprintf(stderr, "Emergency Type: %s\n",
                emergency_type_name(msg.emergency_type));

        fprintf(stderr, "People: %d\n", msg.people);

        // Display GPS coordinates if available
        if (msg.gps_valid == 1)
        {
            fprintf(stderr, "GPS: %f, %f\n",
                    msg.latitude, msg.longitude);
        }
        else
        {
            fprintf(stderr, "GPS unavailable\n");
        }

        // Save the message and prevent duplicates
        if (save_message(msg) != 0)
        {
            return 1;
        }

        // Send ACK only after successful storage.
        // Duplicate messages also receive an ACK.
        if (send_ack(msg.id) != 0)
        {
            return 1;
        }

        fprintf(stderr, "ACK sent\n");
    }

    return 0;
}
