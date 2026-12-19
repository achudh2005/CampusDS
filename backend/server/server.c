#include "server.h"
#include "../common/utils.h"
#include "../common/database.h"
#include "../vendor/cJSON.h"
#include "../../config/config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Server running flag (volatile so signal/shutdown handlers can stop the loop)
static volatile int g_running = 0;

// Module API handler callbacks
static ApiHandlerFn g_student_handler = NULL;
static ApiHandlerFn g_booking_handler = NULL;
static ApiHandlerFn g_service_handler = NULL;

// Register module API handlers.
void server_set_handlers(ApiHandlerFn student_handler,
                         ApiHandlerFn booking_handler,
                         ApiHandlerFn service_handler) {
    g_student_handler = student_handler;
    g_booking_handler = booking_handler;
    g_service_handler = service_handler;
}

// Signal the server loop to exit gracefully.
void server_request_stop(void) {
    g_running = 0;
}

// Case-insensitive prefix check for HTTP header lines.
static int starts_with_ci(const char *str, const char *prefix) {
    while (*prefix) {
        if (tolower((unsigned char)*str) != tolower((unsigned char)*prefix)) {
            return 0;
        }
        str++;
        prefix++;
    }
    return 1;
}

// Parse Content-Length from raw HTTP headers. Returns 0 if not present, -1 if invalid.
static int parse_content_length(const char *headers, size_t headers_len) {
    const char *line = headers;
    const char *end = headers + headers_len;

    while (line < end) {
        const char *line_end = strstr(line, "\r\n");
        if (line_end == NULL || line_end > end) {
            line_end = end;
        }

        if (starts_with_ci(line, "Content-Length:")) {
            const char *val = line + strlen("Content-Length:");
            while (val < line_end && (*val == ' ' || *val == '\t')) {
                val++;
            }
            if (val >= line_end || !isdigit((unsigned char)*val)) {
                return -1;
            }
            long length = strtol(val, NULL, 10);
            if (length < 0 || length > MAX_REQUEST_BODY_SIZE) {
                return -1;
            }
            return (int)length;
        }

        if (line_end == end) {
            break;
        }
        line = line_end + 2;
    }

    return 0;
}

// Serve a static file from the frontend/ directory safely.
static void handle_static_file(SOCKET client_socket, const char *url_path) {
    // Map "/" to "/index.html"
    const char *rel_path = url_path;
    if (strcmp(rel_path, "/") == 0) {
        rel_path = "/index.html";
    }

    // Remove leading '/'
    if (rel_path[0] == '/') {
        rel_path++;
    }

    // Prevent directory traversal attacks (e.g. "../../secret")
    if (!is_safe_relative_path(rel_path)) {
        send_json_message(client_socket, 400, 0, "Invalid file path");
        return;
    }

    char full_path[MAX_PATH_LEN];
    snprintf(full_path, sizeof(full_path), "%s/%s", FRONTEND_DIR, rel_path);

    FILE *fp = fopen(full_path, "rb");
    if (fp == NULL) {
        const char *not_found_html =
            "<!DOCTYPE html><html><head><title>404 Not Found</title></head>"
            "<body><h1>404 - Page Not Found</h1>"
            "<p>The requested resource was not found on CampusDS.</p>"
            "<a href=\"/\">Return to CampusDS</a></body></html>";
        send_http_response(client_socket, 404, "text/html; charset=utf-8",
                           not_found_html, strlen(not_found_html));
        return;
    }

    // Determine file size safely
    fseek(fp, 0, SEEK_END);
    long file_size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    if (file_size < 0) {
        fclose(fp);
        send_json_message(client_socket, 500, 0, "Failed to read file size");
        return;
    }

    char *buffer = (char *)malloc((size_t)file_size + 1);
    if (buffer == NULL) {
        fclose(fp);
        send_json_message(client_socket, 500, 0, "Out of memory reading file");
        return;
    }

    size_t bytes_read = fread(buffer, 1, (size_t)file_size, fp);
    fclose(fp);
    buffer[bytes_read] = '\0';

    const char *content_type = get_content_type(full_path);
    send_http_response(client_socket, 200, content_type, buffer, bytes_read);
    free(buffer);
}

// Handle GET /api/dashboard returning live counts from SQLite.
static void handle_dashboard_api(SOCKET client_socket) {
    int total_students = 0;
    int total_labs = 0;
    int total_bookings = 0;
    int pending_bookings = 0;
    int pending_services = 0;

    if (db_get_dashboard_stats(&total_students, &total_labs,
                               &total_bookings, &pending_bookings,
                               &pending_services) != 0) {
        send_json_message(client_socket, 500, 0, "Failed to fetch dashboard statistics");
        return;
    }

    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        send_json_message(client_socket, 500, 0, "Out of memory");
        return;
    }

    cJSON_AddBoolToObject(root, "success", 1);
    cJSON_AddNumberToObject(root, "total_students", total_students);
    cJSON_AddNumberToObject(root, "total_labs", total_labs);
    cJSON_AddNumberToObject(root, "total_bookings", total_bookings);
    cJSON_AddNumberToObject(root, "pending_bookings", pending_bookings);
    cJSON_AddNumberToObject(root, "pending_services", pending_services);

    send_json_object(client_socket, 200, root);
    cJSON_Delete(root);
}

// Route an incoming API request to the proper handler.
static void route_api_request(SOCKET client_socket, const char *method,
                              const char *path, const char *query,
                              const char *body) {
    // Dashboard statistics endpoint
    if (strcmp(path, "/api/dashboard") == 0) {
        if (strcmp(method, "GET") == 0) {
            handle_dashboard_api(client_socket);
        } else {
            send_json_message(client_socket, 405, 0, "Method not allowed for /api/dashboard");
        }
        return;
    }

    // Safe local shutdown endpoint used by stop.bat
    if (strcmp(path, "/api/shutdown") == 0) {
        if (strcmp(method, "POST") == 0) {
            send_json_message(client_socket, 200, 1, "CampusDS server shutting down");
            server_request_stop();
        } else {
            send_json_message(client_socket, 405, 0, "Use POST to shut down server");
        }
        return;
    }

    // Delegate Student Management routes
    if (strncmp(path, "/api/students", 13) == 0 && g_student_handler != NULL) {
        if (g_student_handler(client_socket, method, path, query, body)) {
            return;
        }
    }

    // Delegate Lab and Booking routes
    if ((strcmp(path, "/api/labs") == 0 || strncmp(path, "/api/bookings", 13) == 0) &&
        g_booking_handler != NULL) {
        if (g_booking_handler(client_socket, method, path, query, body)) {
            return;
        }
    }

    // Delegate Service Request routes
    if (strncmp(path, "/api/services", 13) == 0 && g_service_handler != NULL) {
        if (g_service_handler(client_socket, method, path, query, body)) {
            return;
        }
    }

    send_json_message(client_socket, 404, 0, "API endpoint not found");
}

// Read a complete HTTP request from client_socket and dispatch it.
static void handle_client_connection(SOCKET client_socket) {
    // Set receive timeout (5 seconds) so broken clients cannot hang the server
#ifdef _WIN32
    DWORD timeout_ms = 5000;
    setsockopt(client_socket, SOL_SOCKET, SO_RCVTIMEO, (const char *)&timeout_ms, sizeof(timeout_ms));
#else
    struct timeval recv_tv;
    recv_tv.tv_sec = 5;
    recv_tv.tv_usec = 0;
    setsockopt(client_socket, SOL_SOCKET, SO_RCVTIMEO, &recv_tv, sizeof(recv_tv));
#endif

    char *buffer = (char *)malloc(HTTP_RECV_BUFFER_SIZE + 1);
    if (buffer == NULL) {
        send_json_message(client_socket, 500, 0, "Out of memory");
        return;
    }

    size_t total_read = 0;
    char *header_end = NULL;

    // 1. Read until the end of HTTP headers ("\r\n\r\n")
    while (total_read < HTTP_RECV_BUFFER_SIZE) {
        int bytes = recv(client_socket, buffer + total_read,
                         (int)(HTTP_RECV_BUFFER_SIZE - total_read), 0);
        if (bytes <= 0) {
            break;
        }
        total_read += (size_t)bytes;
        buffer[total_read] = '\0';

        header_end = strstr(buffer, "\r\n\r\n");
        if (header_end != NULL) {
            break;
        }
    }

    if (total_read == 0 || header_end == NULL) {
        if (total_read > 0) {
            send_json_message(client_socket, 400, 0, "Malformed HTTP request headers");
        }
        free(buffer);
        return;
    }

    size_t header_len = (size_t)(header_end - buffer);
    size_t body_offset = header_len + 4;

    // 2. Parse Content-Length and read remaining request body if needed
    int content_length = parse_content_length(buffer, header_len);
    if (content_length < 0) {
        send_json_message(client_socket, 400, 0, "Invalid or oversized Content-Length");
        free(buffer);
        return;
    }

    if (body_offset + (size_t)content_length > HTTP_RECV_BUFFER_SIZE) {
        send_json_message(client_socket, 400, 0, "Request payload too large");
        free(buffer);
        return;
    }

    while (total_read < body_offset + (size_t)content_length) {
        int bytes = recv(client_socket, buffer + total_read,
                         (int)((body_offset + (size_t)content_length) - total_read), 0);
        if (bytes <= 0) {
            send_json_message(client_socket, 400, 0, "Incomplete HTTP request body");
            free(buffer);
            return;
        }
        total_read += (size_t)bytes;
    }

    buffer[body_offset + (size_t)content_length] = '\0';
    const char *body = buffer + body_offset;

    // 3. Parse the request line: "METHOD /path?query HTTP/1.1"
    char *first_line_end = strstr(buffer, "\r\n");
    if (first_line_end == NULL) {
        send_json_message(client_socket, 400, 0, "Invalid HTTP request line");
        free(buffer);
        return;
    }
    *first_line_end = '\0';

    char method[16] = {0};
    char raw_target[MAX_PATH_LEN] = {0};
    char version[16] = {0};

    if (sscanf(buffer, "%15s %511s %15s", method, raw_target, version) != 3) {
        send_json_message(client_socket, 400, 0, "Malformed HTTP request line");
        free(buffer);
        return;
    }

    // Separate URL path and query string
    char path[MAX_PATH_LEN] = {0};
    char query[MAX_PATH_LEN] = {0};
    char *qmark = strchr(raw_target, '?');
    if (qmark != NULL) {
        *qmark = '\0';
        safe_strncpy(path, raw_target, sizeof(path));
        safe_strncpy(query, qmark + 1, sizeof(query));
    } else {
        safe_strncpy(path, raw_target, sizeof(path));
    }

    // 4. Route API requests vs Static frontend files
    if (strncmp(path, "/api/", 5) == 0) {
        route_api_request(client_socket, method, path, query, body);
    } else if (strcmp(method, "GET") == 0) {
        handle_static_file(client_socket, path);
    } else {
        send_json_message(client_socket, 405, 0, "Method not allowed");
    }

    free(buffer);
}

// Start the HTTP server on host:port (127.0.0.1:8080).
int server_start(const char *host, int port) {
#ifdef _WIN32
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
        fprintf(stderr, "[Server Error] WSAStartup failed.\n");
        return -1;
    }
#endif

    SOCKET listen_socket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listen_socket == INVALID_SOCKET) {
        fprintf(stderr, "[Server Error] Failed to create socket: %d\n", net_last_error());
#ifdef _WIN32
        WSACleanup();
#endif
        return -1;
    }

    // Allow quick reuse of address after restart
    int opt = 1;
    setsockopt(listen_socket, SOL_SOCKET, SO_REUSEADDR, (const char *)&opt, sizeof(opt));

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons((unsigned short)port);
    if (inet_pton(AF_INET, host, &server_addr.sin_addr) != 1) {
        fprintf(stderr, "[Server Error] Invalid host address: %s\n", host);
        closesocket(listen_socket);
#ifdef _WIN32
        WSACleanup();
#endif
        return -1;
    }

    if (bind(listen_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        fprintf(stderr, "[Server Error] Bind to %s:%d failed (error %d). Is another server already running?\n",
                host, port, net_last_error());
        closesocket(listen_socket);
#ifdef _WIN32
        WSACleanup();
#endif
        return -1;
    }

    if (listen(listen_socket, SOMAXCONN) == SOCKET_ERROR) {
        fprintf(stderr, "[Server Error] Listen failed: %d\n", net_last_error());
        closesocket(listen_socket);
#ifdef _WIN32
        WSACleanup();
#endif
        return -1;
    }

    g_running = 1;
    printf("[Server] CampusDS HTTP server listening on http://%s:%d\n", host, port);
    fflush(stdout);

    // Accept loop using select() with 250ms timeout so shutdown is responsive and clean
    while (g_running) {
        fd_set read_fds;
        FD_ZERO(&read_fds);
        FD_SET(listen_socket, &read_fds);

        struct timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 250000;

        int ready = select((int)(listen_socket + 1), &read_fds, NULL, NULL, &tv);
        if (ready == SOCKET_ERROR) {
            if (g_running) {
                fprintf(stderr, "[Server Error] select() failed: %d\n", net_last_error());
            }
            break;
        }

        if (ready > 0 && FD_ISSET(listen_socket, &read_fds)) {
            struct sockaddr_in client_addr;
            socklen_t client_len = sizeof(client_addr);
            SOCKET client_socket = accept(listen_socket, (struct sockaddr *)&client_addr, &client_len);
            if (client_socket != INVALID_SOCKET) {
                handle_client_connection(client_socket);
                closesocket(client_socket);
            }
        }
    }

    closesocket(listen_socket);
#ifdef _WIN32
    WSACleanup();
#endif
    printf("[Server] HTTP server stopped cleanly.\n");
    return 0;
}
