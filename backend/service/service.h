#ifndef SERVICE_H
#define SERVICE_H

#include "../common/net_compat.h"

/*
 * Service Request Management Module
 * Uses SQLite for permanent storage and a Priority Queue (Binary Max Heap)
 * so the highest-priority pending request is always processed first.
 */

typedef struct ServiceRequest {
    int request_id;
    char student_id[32];
    char category[32];
    char description[256];
    int priority; // 3 = High, 2 = Medium, 1 = Low
    char status[20];
    char created_at[32];
} ServiceRequest;

// Load all Pending service requests from SQLite into the Binary Max Heap on startup.
// Returns 0 on success, -1 on failure.
int service_module_init(void);

// Free all memory used by the Binary Max Heap.
void service_module_cleanup(void);

// Handle HTTP API requests for /api/services...
// Returns 1 if handled, 0 otherwise.
int service_handle_api(SOCKET client_socket, const char *method,
                       const char *path, const char *query,
                       const char *body);

#endif // SERVICE_H
