#ifndef BOOKING_H
#define BOOKING_H

#include "../common/net_compat.h"

/*
 * Lab and Facility Booking Module
 * Uses SQLite for permanent storage and a Linked-List Queue (FIFO)
 * to process pending booking requests in arrival order.
 */

typedef struct Booking {
    int booking_id;
    char student_id[32];
    int lab_id;
    char lab_name[80];
    char booking_date[16];
    char time_slot[40];
    char status[20];
    char created_at[32];
} Booking;

// Load all pending bookings from SQLite into the FIFO Queue at server startup.
// Returns 0 on success, -1 on error.
int booking_module_init(void);

// Free all memory used by the booking Queue.
void booking_module_cleanup(void);

// Handle HTTP API requests for /api/labs and /api/bookings...
// Returns 1 if handled, 0 otherwise.
int booking_handle_api(SOCKET client_socket, const char *method,
                       const char *path, const char *query,
                       const char *body);

#endif // BOOKING_H
