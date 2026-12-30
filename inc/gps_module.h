#ifndef GPS_MODULE_H
#define GPS_MODULE_H

// Start the GPS module
int gps_start(void);

// Stop the GPS module
void gps_stop(void);

// Get the latest valid GPS position
int gps_get_position(double *latitude, double *longitude);

#endif
