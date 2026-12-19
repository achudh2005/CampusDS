#ifndef SERVER_H
#define SERVER_H

#include "../common/net_compat.h"

/*
 * Local HTTP Server (Winsock2)
 * Listens on 127.0.0.1:8080, serves static frontend files,
 * and routes /api/... requests to backend modules.
 */

// Callback function type for handling module API routes.
// Returns 1 if the route was handled, 0 if not matched.
typedef int (*ApiHandlerFn)(SOCKET client_socket, const char *method,
                            const char *path, const char *query,
                            const char *body);

// Register optional module API handlers (called by main.c during startup).
void server_set_handlers(ApiHandlerFn student_handler,
                         ApiHandlerFn booking_handler,
                         ApiHandlerFn service_handler);

// Start the blocking HTTP server loop on the given host and port.
// Returns 0 on clean shutdown, -1 on initialization error.
int server_start(const char *host, int port);

// Request the server to stop gracefully after finishing the current request.
void server_request_stop(void);

#endif // SERVER_H
