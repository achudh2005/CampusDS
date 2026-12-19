#ifndef CONFIG_H
#define CONFIG_H

/*
 * CampusDS Configuration File
 * Centralizes server, database, and data structure constants.
 */

// Server configuration: listen strictly on localhost (127.0.0.1) port 8080
#define SERVER_HOST "127.0.0.1"
#define SERVER_PORT 8080

// File system paths (relative to the CampusDS project root)
#define DB_PATH "database/campus.db"
#define FRONTEND_DIR "frontend"
#define PID_FILE "campusds.pid"

// HTTP server limits
#define HTTP_RECV_BUFFER_SIZE 65536
#define MAX_REQUEST_BODY_SIZE 32768
#define MAX_PATH_LEN 512

// Hash Table size (prime number to reduce collisions in separate chaining)
#define HASH_TABLE_SIZE 101

// Initial capacity of the Binary Max Heap (grows dynamically if needed)
#define INITIAL_HEAP_CAPACITY 64

// Priority values for Service Requests
#define PRIORITY_LOW 1
#define PRIORITY_MEDIUM 2
#define PRIORITY_HIGH 3

#endif // CONFIG_H
