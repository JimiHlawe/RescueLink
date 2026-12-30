#include <stdio.h>   // File operations
#include <limits.h>  // UINT_MAX
#include <errno.h>   // Error codes
#include <unistd.h>  // fsync and close
#include <fcntl.h>   // open and file flags
#include <string.h>  // strchr
#include "storage.h"


// Read a stored SOS message.
// Return 1 on success, 0 on EOF, -1 on error.
static int read_stored_message(FILE *file, Message *msg)
{
    char line[128];  // Stored message
    char extra;      // Detect extra data
    int offset = 0;  // Position after the first six fields

    // Read one line and check for EOF or error
    if (fgets(line, sizeof(line), file) == NULL)
        return ferror(file) ? -1 : 0;

    // Reject lines that are too long
    if (strchr(line, '\n') == NULL && !feof(file))
        return -1;

    // Read the first six fields.
    // %n saves the position reached in the string.
    if (sscanf(line, "%d %u %d %d %lf %lf %n",
               &msg->type,
               &msg->id,
               &msg->people,
               &msg->gps_valid,
               &msg->latitude,
               &msg->longitude,
               &offset) != 6)
        return -1;

    if (line[offset] == '\0')
    {
        // Support old messages without emergency type
        msg->emergency_type = EMERGENCY_GENERAL;
    }
    else if (sscanf(line + offset, "%d %c",
                    &msg->emergency_type, &extra) != 1)
    {
        // Reject invalid emergency type format
        return -1;
    }

    // Validate message type and emergency type
    if (msg->type != MSG_SOS ||
        msg->emergency_type < 0 ||
        msg->emergency_type >= EMERGENCY_COUNT)
        return -1;

    return 1;
}


// Flush and synchronize file data to storage
static int sync_file(FILE *file)
{
    // Flush the standard I/O buffer
    if (fflush(file) != 0)
    {
        perror("fflush");
        return 1;
    }

    // Synchronize file data with storage
    if (fsync(fileno(file)) != 0)
    {
        perror("fsync");
        return 1;
    }

    return 0;
}


// Synchronize directory changes after rename or remove
static int sync_directory(void)
{
    // Open the data directory
    int fd = open("data", O_RDONLY | O_DIRECTORY);

    if (fd < 0)
    {
        perror("open directory");
        return 1;
    }

    // Synchronize changes to directory entries
    if (fsync(fd) != 0)
    {
        perror("fsync directory");
        close(fd);
        return 1;
    }

    if (close(fd) != 0)
    {
        perror("close");
        return 1;
    }

    return 0;
}


// Read the current message ID and save the next ID.
// Return 0 on success, 1 on error.
int get_next_id(unsigned int *id)
{
    // Open the file containing the next available ID
    FILE *file = fopen("data/next_id", "r");

    if (file == NULL)
    {
        perror("fopen");
        return 1;
    }

    // Read and validate ID. Prevent integer overflow.
    if (fscanf(file, "%u", id) != 1 ||
        *id == 0 || *id == UINT_MAX)
    {
        fprintf(stderr, "Invalid message ID\n");
        fclose(file);
        return 1;
    }

    if (fclose(file) != 0)
    {
        perror("fclose");
        return 1;
    }

    // Write the updated ID to a temporary file
    file = fopen("data/next_id.tmp", "w");

    if (file == NULL)
    {
        perror("fopen");
        return 1;
    }

    // Reserve the next ID for future messages
    if (fprintf(file, "%u\n", *id + 1) < 0)
    {
        perror("fprintf");
        fclose(file);
        return 1;
    }

    // Synchronize the temporary file before replacing the old file
    if (sync_file(file) != 0)
    {
        fclose(file);
        return 1;
    }

    if (fclose(file) != 0)
    {
        perror("fclose");
        return 1;
    }

    // Replace the old ID file atomically
    if (rename("data/next_id.tmp", "data/next_id") != 0)
    {
        perror("rename");
        return 1;
    }

    return sync_directory();
}


// Save a pending SOS message before transmission.
// Return 0 on success, 1 on error.
int save_pending(Message msg)
{
    // Write to a temporary file first
    FILE *file = fopen("data/pending.tmp", "w");

    if (file == NULL)
    {
        perror("fopen");
        return 1;
    }

    // Convert the Message structure to text
    if (fprintf(file, "%d %u %d %d %f %f %d\n",
                msg.type,
                msg.id,
                msg.people,
                msg.gps_valid,
                msg.latitude,
                msg.longitude,
                msg.emergency_type) < 0)
    {
        perror("fprintf");
        fclose(file);
        return 1;
    }

    // Synchronize the pending message to storage
    if (sync_file(file) != 0)
    {
        fclose(file);
        return 1;
    }

    if (fclose(file) != 0)
    {
        perror("fclose");
        return 1;
    }

    // Replace the pending file after a successful write
    if (rename("data/pending.tmp", "data/pending.log") != 0)
    {
        perror("rename");
        return 1;
    }

    return sync_directory();
}


// Load a previously saved pending message.
// Return 1 if found, 0 if not found, -1 on error.
int load_pending(Message *msg)
{
    FILE *file = fopen("data/pending.log", "r");

    if (file == NULL)
    {
        // Missing file means there is no pending message
        if (errno == ENOENT)
        {
            return 0;
        }

        perror("fopen");
        return -1;
    }

    // Read and validate the stored message
    if (read_stored_message(file, msg) != 1)
    {
        fprintf(stderr, "Invalid pending message\n");
        fclose(file);
        return -1;
    }

    if (fclose(file) != 0)
    {
        perror("fclose");
        return -1;
    }

    return 1;
}


// Remove the pending message after receiving ACK.
// Return 0 on success, 1 on error.
int clear_pending(void)
{
    if (remove("data/pending.log") != 0)
    {
        perror("remove");
        return 1;
    }

    // Synchronize the file removal
    return sync_directory();
}


// Save a received SOS and prevent duplicate messages.
// Return 0 on success, 1 on error.
int save_message(Message msg)
{
    // Open the log for reading and appending
    FILE *file = fopen("data/emergency.log", "a+");

    Message saved;  // Previously stored message
    int found = 0;  // Duplicate flag
    int result;     // Reading result

    if (file == NULL)
    {
        perror("fopen");
        return 1;
    }

    // Start reading from the beginning of the file
    rewind(file);

    // Search for an existing message with the same ID
    while ((result = read_stored_message(file, &saved)) == 1)
    {
        if (saved.id == msg.id)
        {
            found = 1;
            break;
        }
    }

    // Save only if the message was not found
    if (found == 0)
    {
        // Stop if reading the log failed
        if (result < 0)
        {
            fprintf(stderr, "Error reading log file\n");
            fclose(file);
            return 1;
        }

        // Append the new SOS message to the log
        if (fprintf(file, "%d %u %d %d %f %f %d\n",
                    msg.type,
                    msg.id,
                    msg.people,
                    msg.gps_valid,
                    msg.latitude,
                    msg.longitude,
                    msg.emergency_type) < 0)
        {
            perror("fprintf");
            fclose(file);
            return 1;
        }
    }

    // Synchronize stored data before returning success
    if (sync_file(file) != 0)
    {
        fclose(file);
        return 1;
    }

    if (fclose(file) != 0)
    {
        perror("fclose");
        return 1;
    }

    if (sync_directory() != 0)
    {
        return 1;
    }

    // Report whether the message is new or duplicated
    if (found == 1)
    {
        fprintf(stderr, "Duplicate SOS detected\n");
    }
    else
    {
        fprintf(stderr, "SOS saved to file\n");
    }

    return 0;
}
