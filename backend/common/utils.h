#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>
#include "net_compat.h"
#include "../vendor/cJSON.h"

/*
 * Common utility functions for string handling, validation,
 * security checks, and HTTP/JSON response formatting.
 */

// Copy src into dest safely, always null-terminating dest.
void safe_strncpy(char *dest, const char *src, size_t dest_size);

// Remove leading and trailing whitespace characters in-place.
void trim_whitespace(char *str);

// Decode a URL-encoded string (e.g. %20 -> space, + -> space).
void url_decode(const char *src, char *dest, size_t dest_size);

// Basic input validation helpers. Returns 1 if valid, 0 if invalid.
int is_non_empty(const char *str);
int is_valid_email(const char *email);
int is_valid_phone(const char *phone);
int is_valid_date(const char *date_str);

// Check that a requested URL path is safe and does not attempt directory traversal.
int is_safe_relative_path(const char *path);

// Return the appropriate HTTP Content-Type header for a file extension.
const char *get_content_type(const char *file_path);

// Return the standard HTTP reason phrase (e.g. "OK", "Created", "Bad Request").
const char *get_status_text(int status_code);

// Send a complete HTTP response over a Winsock client socket.
void send_http_response(SOCKET client_socket, int status_code,
                        const char *content_type, const char *body, size_t body_len);

// Send a standard JSON status response: {"success": true/false, "message": "..."}.
void send_json_message(SOCKET client_socket, int status_code, int success, const char *message);

// Serialize a cJSON object and send it as an HTTP JSON response.
void send_json_object(SOCKET client_socket, int status_code, cJSON *json_obj);

#endif // UTILS_H
