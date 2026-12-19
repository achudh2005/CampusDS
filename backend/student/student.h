#ifndef STUDENT_H
#define STUDENT_H

#include "../common/net_compat.h"

/*
 * Student Management Module
 * Combines SQLite persistence with:
 *   1. Singly Linked List (for storing and traversing all students)
 *   2. Hash Table with Separate Chaining (for fast O(1) Student ID lookup)
 */

typedef struct Student {
    char student_id[32];
    char name[100];
    char department[64];
    int semester;
    char email[100];
    char phone[24];
} Student;

// Load all student records from SQLite into the Linked List and Hash Table.
// Returns 0 on success, -1 on failure.
int student_module_init(void);

// Free all memory used by the student Linked List and Hash Table.
void student_module_cleanup(void);

// Check if a student ID exists using the Hash Table (O(1) average time).
// Returns 1 if found, 0 if not found.
int student_exists(const char *student_id);

// Handle HTTP API requests for /api/students and /api/students/...
// Returns 1 if the request was handled, 0 otherwise.
int student_handle_api(SOCKET client_socket, const char *method,
                       const char *path, const char *query,
                       const char *body);

#endif // STUDENT_H
