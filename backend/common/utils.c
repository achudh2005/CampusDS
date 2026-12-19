#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

// Copy src into dest safely, always null-terminating dest.
void safe_strncpy(char *dest, const char *src, size_t dest_size) {
    if (dest == NULL || dest_size == 0) {
        return;
    }
    if (src == NULL) {
        dest[0] = '\0';
        return;
    }
    strncpy(dest, src, dest_size - 1);
    dest[dest_size - 1] = '\0';
}

// Remove leading and trailing whitespace characters in-place.
void trim_whitespace(char *str) {
    if (str == NULL) {
        return;
    }
    char *start = str;
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != str) {
        memmove(str, start, strlen(start) + 1);
    }
    size_t len = strlen(str);
    while (len > 0 && isspace((unsigned char)str[len - 1])) {
        str[len - 1] = '\0';
        len--;
    }
}

// Convert a single hex digit character to its integer value (0-15), or -1 if invalid.
static int hex_to_int(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Decode a URL-encoded string (e.g. %20 -> space, + -> space).
void url_decode(const char *src, char *dest, size_t dest_size) {
    if (dest == NULL || dest_size == 0) {
        return;
    }
    if (src == NULL) {
        dest[0] = '\0';
        return;
    }
    size_t i = 0;
    size_t j = 0;
    while (src[i] != '\0' && j + 1 < dest_size) {
        if (src[i] == '%' && isxdigit((unsigned char)src[i + 1]) && isxdigit((unsigned char)src[i + 2])) {
            int high = hex_to_int(src[i + 1]);
            int low = hex_to_int(src[i + 2]);
            if (high >= 0 && low >= 0) {
                dest[j++] = (char)((high << 4) | low);
                i += 3;
                continue;
            }
        } else if (src[i] == '+') {
            dest[j++] = ' ';
            i++;
            continue;
        }
        dest[j++] = src[i++];
    }
    dest[j] = '\0';
}

// Return 1 if string is non-NULL and contains at least one non-whitespace character.
int is_non_empty(const char *str) {
    if (str == NULL) {
        return 0;
    }
    while (*str != '\0') {
        if (!isspace((unsigned char)*str)) {
            return 1;
        }
        str++;
    }
    return 0;
}

// Basic email validation: must contain '@' and '.' in reasonable positions.
int is_valid_email(const char *email) {
    if (!is_non_empty(email)) {
        return 0;
    }
    const char *at = strchr(email, '@');
    if (at == NULL || at == email) {
        return 0;
    }
    const char *dot = strchr(at + 1, '.');
    if (dot == NULL || dot == at + 1 || *(dot + 1) == '\0') {
        return 0;
    }
    return 1;
}

// Basic phone validation: 7 to 15 digits (spaces, '+', '-' allowed).
int is_valid_phone(const char *phone) {
    if (!is_non_empty(phone)) {
        return 0;
    }
    int digit_count = 0;
    for (size_t i = 0; phone[i] != '\0'; i++) {
        unsigned char c = (unsigned char)phone[i];
        if (isdigit(c)) {
            digit_count++;
        } else if (c != '+' && c != '-' && c != ' ' && c != '(' && c != ')') {
            return 0;
        }
    }
    return (digit_count >= 7 && digit_count <= 15);
}

// Validate date string format YYYY-MM-DD.
int is_valid_date(const char *date_str) {
    if (date_str == NULL || strlen(date_str) != 10) {
        return 0;
    }
    for (int i = 0; i < 10; i++) {
        if (i == 4 || i == 7) {
            if (date_str[i] != '-') return 0;
        } else {
            if (!isdigit((unsigned char)date_str[i])) return 0;
        }
    }
    int year = atoi(date_str);
    int month = atoi(date_str + 5);
    int day = atoi(date_str + 8);
    if (year < 2000 || year > 2100) return 0;
    if (month < 1 || month > 12) return 0;
    if (day < 1 || day > 31) return 0;
    return 1;
}

// Prevent directory traversal when serving static files.
// Disallows "..", backslashes, colons (drive letters), and null bytes.
int is_safe_relative_path(const char *path) {
    if (path == NULL || path[0] == '\0') {
        return 0;
    }
    if (strstr(path, "..") != NULL) {
        return 0;
    }
    if (strchr(path, '\\') != NULL || strchr(path, ':') != NULL) {
        return 0;
    }
    return 1;
}

// Map file extension to HTTP Content-Type header value.
const char *get_content_type(const char *file_path) {
    if (file_path == NULL) {
        return "application/octet-stream";
    }
    const char *ext = strrchr(file_path, '.');
    if (ext == NULL) {
        return "application/octet-stream";
    }
    if (strcmp(ext, ".html") == 0 || strcmp(ext, ".htm") == 0) {
        return "text/html; charset=utf-8";
    }
    if (strcmp(ext, ".css") == 0) {
        return "text/css; charset=utf-8";
    }
    if (strcmp(ext, ".js") == 0) {
        return "application/javascript; charset=utf-8";
    }
    if (strcmp(ext, ".json") == 0) {
        return "application/json; charset=utf-8";
    }
    if (strcmp(ext, ".svg") == 0) {
        return "image/svg+xml";
    }
    if (strcmp(ext, ".png") == 0) {
        return "image/png";
    }
    if (strcmp(ext, ".ico") == 0) {
        return "image/x-icon";
    }
    return "application/octet-stream";
}

// Return standard HTTP status phrase.
const char *get_status_text(int status_code) {
    switch (status_code) {
        case 200: return "OK";
        case 201: return "Created";
        case 400: return "Bad Request";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        case 409: return "Conflict";
        case 500: return "Internal Server Error";
        default:  return "OK";
    }
}

// Send all bytes in buffer reliably over Winsock socket.
static int send_all(SOCKET sock, const char *data, size_t len) {
    size_t total_sent = 0;
    while (total_sent < len) {
        int remaining = (int)(len - total_sent);
        int sent = send(sock, data + total_sent, remaining, 0);
        if (sent == SOCKET_ERROR || sent <= 0) {
            return -1;
        }
        total_sent += (size_t)sent;
    }
    return 0;
}

// Send a complete HTTP/1.1 response with headers and body.
void send_http_response(SOCKET client_socket, int status_code,
                        const char *content_type, const char *body, size_t body_len) {
    char header[512];
    const char *status_text = get_status_text(status_code);
    const char *safe_ct = (content_type != NULL) ? content_type : "text/plain; charset=utf-8";

    int header_len = snprintf(
        header, sizeof(header),
        "HTTP/1.1 %d %s\r\n"
        "Content-Type: %s\r\n"
        "Content-Length: %zu\r\n"
        "Cache-Control: no-store\r\n"
        "Connection: close\r\n"
        "\r\n",
        status_code, status_text, safe_ct, body_len
    );

    if (header_len > 0) {
        send_all(client_socket, header, (size_t)header_len);
    }
    if (body != NULL && body_len > 0) {
        send_all(client_socket, body, body_len);
    }
}

// Send a JSON response with "success" and "message" fields.
void send_json_message(SOCKET client_socket, int status_code, int success, const char *message) {
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        const char *fallback = "{\"success\":false,\"message\":\"Out of memory\"}";
        send_http_response(client_socket, 500, "application/json; charset=utf-8", fallback, strlen(fallback));
        return;
    }
    cJSON_AddBoolToObject(root, "success", success ? 1 : 0);
    cJSON_AddStringToObject(root, "message", (message != NULL) ? message : "");

    char *json_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);

    if (json_str == NULL) {
        const char *fallback = "{\"success\":false,\"message\":\"JSON serialization failed\"}";
        send_http_response(client_socket, 500, "application/json; charset=utf-8", fallback, strlen(fallback));
        return;
    }

    send_http_response(client_socket, status_code, "application/json; charset=utf-8", json_str, strlen(json_str));
    free(json_str);
}

// Serialize a cJSON object and send it as an HTTP JSON response.
void send_json_object(SOCKET client_socket, int status_code, cJSON *json_obj) {
    if (json_obj == NULL) {
        send_json_message(client_socket, 500, 0, "Internal JSON error");
        return;
    }
    char *json_str = cJSON_PrintUnformatted(json_obj);
    if (json_str == NULL) {
        send_json_message(client_socket, 500, 0, "JSON serialization failed");
        return;
    }
    send_http_response(client_socket, status_code, "application/json; charset=utf-8", json_str, strlen(json_str));
    free(json_str);
}
