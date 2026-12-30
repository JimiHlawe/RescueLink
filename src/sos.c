#include <stdio.h>
#include <pthread.h>  // Threads and mutex
#include <unistd.h>   // sleep and usleep
#include "protocol.h"
#include "storage.h"
#include "communication.h"
#include "gps_module.h"
#include "lcd.h"
#include "led.h"
#include "sos.h"

#define MAX_ATTEMPTS 3  // Maximum attempts per SOS process

// SOS process states
#define STATUS_PREPARING 0
#define STATUS_PENDING 1
#define STATUS_CONFIRMED 2
#define STATUS_FAILED 3

// Data passed to the communication thread
typedef struct {
    int people;
    int emergency_type;
} SosRequest;

// Shared status between the main and communication threads
static int status = STATUS_PREPARING;

// Mutex protects access to the shared status
static pthread_mutex_t status_mutex = PTHREAD_MUTEX_INITIALIZER;


// Update the shared status safely
static void set_status(int new_status)
{
    pthread_mutex_lock(&status_mutex);

    status = new_status;

    pthread_mutex_unlock(&status_mutex);
}


// Read the shared status safely
static int get_status(void)
{
    int current;

    pthread_mutex_lock(&status_mutex);

    current = status;

    pthread_mutex_unlock(&status_mutex);

    return current;
}


// Prepare, save and send an SOS message.
// Return 0 on confirmation, 1 on failure.
static int process_sos(int people, int emergency_type)
{
    Message msg = {0}; // Initialize message fields
    int pending;       // Pending message result
    int attempt;       // Current attempt number
    int result;        // ACK result

    // Check for an existing pending SOS
    pending = load_pending(&msg);

    if (pending < 0)
    {
        return 1;
    }

    // Create a new message only if no pending SOS exists
    if (pending == 0)
    {
        msg.type = MSG_SOS;
        msg.people = people;
        msg.emergency_type = emergency_type;

        // Get the latest available GPS position
        msg.gps_valid = gps_get_position(
                            &msg.latitude,
                            &msg.longitude);

        // Get a unique message ID from storage
        if (get_next_id(&msg.id) != 0)
        {
            return 1;
        }

        // Save the message before sending it
        if (save_pending(msg) != 0)
        {
            return 1;
        }

        fprintf(stderr, "SOS saved as pending\n");
    }
    else
    {
        // Retry the existing pending message
        fprintf(stderr, "Pending SOS loaded\n");
    }

    // Notify the main thread that the SOS is pending
    set_status(STATUS_PENDING);

    // Print message information to stderr
    fprintf(stderr, "Message ID: %u\n", msg.id);

    fprintf(stderr, "Emergency Type: %s\n",
            emergency_type_name(msg.emergency_type));

    fprintf(stderr, "People: %d\n", msg.people);

    if (msg.gps_valid)
    {
        fprintf(stderr, "GPS: %f, %f\n",
                msg.latitude, msg.longitude);
    }
    else
    {
        fprintf(stderr, "GPS unavailable\n");
    }

    // Retry the same message up to three times
    for (attempt = 1; attempt <= MAX_ATTEMPTS; attempt++)
    {
        fprintf(stderr, "Attempt %d/%d\n",
                attempt, MAX_ATTEMPTS);

        // Send the SOS message
        if (send_sos(msg) != 0)
        {
            return 1;
        }

        fprintf(stderr, "SOS sent\n");
        fprintf(stderr, "Waiting for ACK...\n");

        // Wait for an ACK with the same message ID
        result = wait_for_ack(msg.id);

        if (result == 1)
        {
            // Remove the pending message after confirmation
            if (clear_pending() != 0)
            {
                return 1;
            }

            fprintf(stderr, "SOS confirmed\n");
            return 0;
        }

        // Stop on communication errors
        if (result < 0)
        {
            fprintf(stderr,
                    "Communication error - SOS remains pending\n");

            return 1;
        }

        // Timeout occurred, continue to the next attempt
        fprintf(stderr, "ACK timeout\n");
    }

    // Keep the message for future retries
    fprintf(stderr, "All attempts failed\n");
    fprintf(stderr, "SOS remains pending\n");

    return 1;
}


// Handle SOS communication in a separate thread
static void *communication_thread(void *arg)
{
    // Get the request passed by pthread_create
    SosRequest *request = arg;

    // Run the SOS process and update the shared status
    if (process_sos(request->people,
                    request->emergency_type) == 0)
    {
        set_status(STATUS_CONFIRMED);
    }
    else
    {
        set_status(STATUS_FAILED);
    }

    return NULL;
}


// Run SOS communication and update the LCD and LED.
// Return 0 on confirmation, 1 on failure, -1 on thread error.
int run_sos(int people, int emergency_type)
{
    pthread_t thread; // Communication thread ID

    // Data passed to the communication thread
    SosRequest request = {people, emergency_type};

    int current;            // Current SOS status
    int previous = -1;      // Force the first status update
    int result;             // Thread operation result
    int led_value = LED_ON; // Current LED value

    // Set the initial SOS status
    set_status(STATUS_PREPARING);

    led_set(LED_ON);

    lcd_show("Preparing SOS", "Please wait");

    // Start the communication thread
    result = pthread_create(&thread, NULL,
                            communication_thread, &request);

    if (result != 0)
    {
        fprintf(stderr, "pthread_create failed: %d\n",
                result);

        return -1;
    }

    // Update the display while communication is running
    while (1)
    {
        // Read the shared status using the mutex
        current = get_status();

        // Update LCD only when the status changes
        if (current != previous)
        {
            if (current == STATUS_PREPARING)
            {
                fprintf(stderr, "LCD: Preparing\n");
            }
            else if (current == STATUS_PENDING)
            {
                fprintf(stderr, "LCD: Pending\n");

                lcd_show("SOS Pending", "Waiting for ACK");
            }
            else if (current == STATUS_CONFIRMED)
            {
                led_set(LED_OFF);

                fprintf(stderr, "LCD: Confirmed\n");

                lcd_show("SOS Confirmed", "ACK received");
            }
            else if (current == STATUS_FAILED)
            {
                led_set(LED_ON);

                fprintf(stderr, "LCD: Not confirmed\n");

                lcd_show("Not confirmed", "Auto retry soon");
            }

            // Save the last displayed status
            previous = current;
        }

        // Stop waiting when the SOS process finishes
        if (current == STATUS_CONFIRMED ||
            current == STATUS_FAILED)
        {
            break;
        }

        // Toggle the LED every 250 milliseconds
        led_set(led_value);
        led_value = !led_value;

        usleep(250000);
    }

    // Wait for the joinable communication thread to finish
    result = pthread_join(thread, NULL);

    if (result != 0)
    {
        fprintf(stderr, "pthread_join failed: %d\n",
                result);

        return -1;
    }

#ifdef RESCUELINK_RPI
    // Keep the final status visible on the Raspberry Pi LCD
    sleep(2);
#endif

    // Return the final SOS result
    if (current == STATUS_CONFIRMED)
    {
        return 0;
    }

    return 1;
}


// Release the mutex when the SOS module is closed
void sos_close(void)
{
    pthread_mutex_destroy(&status_mutex);
}
