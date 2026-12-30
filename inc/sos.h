#ifndef SOS_H
#define SOS_H

// Send an SOS and wait for confirmation
int run_sos(int people, int emergency_type);

// Release SOS resources
void sos_close(void);

#endif
