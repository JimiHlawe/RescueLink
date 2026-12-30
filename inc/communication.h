#ifndef COMMUNICATION_H
#define COMMUNICATION_H

#include "protocol.h"

// Convert emergency type to text
const char *emergency_type_name(int type);

// Send an SOS message
int send_sos(Message msg);

// Receive and validate an SOS message
int receive_message(Message *msg);

// Send ACK with the received message ID
int send_ack(unsigned int id);

// Wait for a matching ACK with timeout
int wait_for_ack(unsigned int id);

#endif
