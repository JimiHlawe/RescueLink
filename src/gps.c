#include <stdio.h>
#include <math.h>     // isfinite
#include <pthread.h>  // Threads and mutex
#include <unistd.h>   // sleep
#include <time.h>     // Time measurement
#include <gps.h>      // libgps
#include "gps_module.h"

// Maximum age of a valid GPS position in milliseconds
#define GPS_MAX_AGE_MS 5000

// GPS thread and mutex for shared data
static pthread_t thread;
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

static int running = 0; // GPS thread running flag
static int valid = 0;   // GPS position validity

// Latest saved GPS position and its timestamp
static double saved_latitude = 0.0;
static double saved_longitude = 0.0;
static long long fix_time = 0;


// Get monotonic time in milliseconds
static long long current_time_ms(void)
{
    struct timespec now;

    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
    {
        return -1;
    }

    // Convert seconds and nanoseconds to milliseconds
    return (long long)now.tv_sec * 1000 +
           now.tv_nsec / 1000000;
}


// Read the running flag safely
static int is_running(void)
{
    int result;

    pthread_mutex_lock(&mutex);

    result = running;

    pthread_mutex_unlock(&mutex);

    return result;
}


// Update the shared GPS position safely
static void update_position(int new_valid,
                            double latitude,
                            double longitude)
{
    long long now = current_time_ms();

    pthread_mutex_lock(&mutex);

    // Save position, validity and timestamp
    valid = new_valid && now >= 0;
    saved_latitude = latitude;
    saved_longitude = longitude;
    fix_time = now;

    pthread_mutex_unlock(&mutex);
}


// Read GPS data in a separate thread
static void *gps_thread(void *arg)
{
    struct gps_data_t gps_data;

    // This thread does not use an argument
    (void)arg;

    while (is_running())
    {
        // Connect to the local gpsd service
        if (gps_open("127.0.0.1",
                     DEFAULT_GPSD_PORT,
                     &gps_data) != 0)
        {
            // Mark GPS unavailable and try again
            update_position(0, 0.0, 0.0);
            sleep(1);
            continue;
        }

        // Enable GPS data streaming in JSON format
        if (gps_stream(&gps_data,
                       WATCH_ENABLE | WATCH_JSON,
                       NULL) != 0)
        {
            gps_close(&gps_data);
            sleep(1);
            continue;
        }

        fprintf(stderr, "GPSD connected\n");

        // Read GPS data while the thread is running
        while (is_running())
        {
            // Wait up to one second for GPS data
            if (!gps_waiting(&gps_data, 1000000))
            {
                continue;
            }

            // Clear flags before reading new data
            gps_data.set = 0;

            // Read GPS data from gpsd
            if (gps_read(&gps_data, NULL, 0) < 0)
            {
                break;
            }

            // Mark position invalid if GPS loses its fix
            if ((gps_data.set & MODE_SET) &&
                gps_data.fix.mode < MODE_2D)
            {
                update_position(0, 0.0, 0.0);
            }

            // Save coordinates only if a valid fix is available
            else if ((gps_data.set & LATLON_SET) &&
                     gps_data.fix.mode >= MODE_2D &&
                     isfinite(gps_data.fix.latitude) &&
                     isfinite(gps_data.fix.longitude))
            {
                update_position(1,
                                gps_data.fix.latitude,
                                gps_data.fix.longitude);
            }
        }

        // Disable streaming and close the gpsd connection
        gps_stream(&gps_data, WATCH_DISABLE, NULL);
        gps_close(&gps_data);

        // Invalidate the last position after disconnection
        update_position(0, 0.0, 0.0);

        // Wait before attempting to reconnect
        if (is_running())
        {
            sleep(1);
        }
    }

    return NULL;
}


// Start the GPS thread.
// Return 0 on success, 1 on error.
int gps_start(void)
{
    // Enable the running flag
    pthread_mutex_lock(&mutex);

    running = 1;

    pthread_mutex_unlock(&mutex);

    // Create the GPS thread
    if (pthread_create(&thread, NULL,
                       gps_thread, NULL) != 0)
    {
        pthread_mutex_lock(&mutex);
        running = 0;
        pthread_mutex_unlock(&mutex);

        fprintf(stderr, "GPS thread creation failed\n");
        return 1;
    }

    return 0;
}


// Stop the GPS thread
void gps_stop(void)
{
    // Tell the thread to stop
    pthread_mutex_lock(&mutex);

    running = 0;

    pthread_mutex_unlock(&mutex);

    // Wait for the GPS thread to finish
    pthread_join(thread, NULL);
}


// Get the latest GPS position.
// Return 1 if valid, 0 if unavailable.
int gps_get_position(double *latitude, double *longitude)
{
    int result = 0;
    long long now = current_time_ms();

    // Default coordinates if GPS is unavailable
    *latitude = 0.0;
    *longitude = 0.0;

    pthread_mutex_lock(&mutex);

    // Use only valid coordinates that are not older than 5 seconds
    if (valid &&
        now >= fix_time &&
        now - fix_time <= GPS_MAX_AGE_MS)
    {
        *latitude = saved_latitude;
        *longitude = saved_longitude;

        result = 1;
    }

    pthread_mutex_unlock(&mutex);

    return result;
}
