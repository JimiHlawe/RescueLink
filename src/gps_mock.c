#include "gps_module.h"

// Mock GPS module for VM testing without GPS hardware

// No hardware initialization is required
int gps_start(void)
{
    return 0;
}


// No hardware resources to release
void gps_stop(void)
{
}


// Simulate an unavailable GPS position
int gps_get_position(double *latitude, double *longitude)
{
    *latitude = 0.0;
    *longitude = 0.0;

    return 0;
}
