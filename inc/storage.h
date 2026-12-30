#ifndef STORAGE_H
#define STORAGE_H

#include "protocol.h"

// Message ID management
int get_next_id(unsigned int *id);

// Pending message management
int save_pending(Message msg);
int load_pending(Message *msg);
int clear_pending(void);

// Save received SOS and prevent duplicates
int save_message(Message msg);

#endif
