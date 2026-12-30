#ifndef PROTOCOL_H
#define PROTOCOL_H

// Message types
#define MSG_SOS 1
#define MSG_ACK 2

// Emergency types
#define EMERGENCY_GENERAL 0
#define EMERGENCY_MEDICAL 1
#define EMERGENCY_FIRE 2
#define EMERGENCY_POLICE 3
#define EMERGENCY_RESCUE 4

// Number of emergency types
#define EMERGENCY_COUNT 5

// Shared message structure
typedef struct {
    int type;             // SOS or ACK
    unsigned int id;      // Message ID
    int people;           // Number of people
    int gps_valid;        // GPS position is valid
    double latitude;      // GPS latitude
    double longitude;     // GPS longitude
    int emergency_type;   // Type of emergency
} Message;

#endif
