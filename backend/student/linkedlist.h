#ifndef LINKEDLIST_H
#define LINKEDLIST_H

#include "student.h"

/*
 * Singly Linked List for Student Records
 * Used to store all loaded students in memory and traverse them for display.
 */

typedef struct StudentNode {
    Student data;
    struct StudentNode *next;
} StudentNode;

typedef struct StudentList {
    StudentNode *head;
    int count;
} StudentList;

// Initialize an empty singly linked list.
void list_init(StudentList *list);

// Insert a new student at the beginning of the linked list.
// Returns 0 on success, -1 on memory allocation failure or duplicate ID.
int list_insert(StudentList *list, const Student *student);

// Update an existing student's details in the linked list.
// Returns 0 on success, -1 if the student ID was not found.
int list_update(StudentList *list, const Student *student);

// Delete a student from the linked list by Student ID.
// Returns 0 on success, -1 if not found.
int list_delete(StudentList *list, const char *student_id);

// Traverse the linked list to find a student by ID.
// Returns pointer to Student inside the node, or NULL if not found.
Student *list_find(const StudentList *list, const char *student_id);

// Traverse and print all students in the linked list (useful for testing/debugging).
void list_display(const StudentList *list);

// Free all nodes in the linked list.
void list_free(StudentList *list);

#endif // LINKEDLIST_H
