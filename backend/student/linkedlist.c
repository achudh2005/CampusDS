#include "linkedlist.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Initialize an empty singly linked list.
void list_init(StudentList *list) {
    if (list == NULL) {
        return;
    }
    list->head = NULL;
    list->count = 0;
}

// Insert a new student at the beginning of the linked list.
// Inserting at the head takes O(1) constant time.
int list_insert(StudentList *list, const Student *student) {
    if (list == NULL || student == NULL) {
        return -1;
    }

    // Prevent duplicate student IDs in the list
    if (list_find(list, student->student_id) != NULL) {
        return -1;
    }

    StudentNode *new_node = (StudentNode *)malloc(sizeof(StudentNode));
    if (new_node == NULL) {
        fprintf(stderr, "[LinkedList Error] Memory allocation failed.\n");
        return -1;
    }

    new_node->data = *student;
    new_node->next = list->head;
    list->head = new_node;
    list->count++;

    return 0;
}

// Traverse the linked list to update an existing student's record.
int list_update(StudentList *list, const Student *student) {
    if (list == NULL || student == NULL) {
        return -1;
    }

    StudentNode *current = list->head;
    while (current != NULL) {
        if (strcmp(current->data.student_id, student->student_id) == 0) {
            current->data = *student;
            return 0;
        }
        current = current->next;
    }

    return -1;
}

// Delete a student node from the linked list by matching Student ID.
int list_delete(StudentList *list, const char *student_id) {
    if (list == NULL || student_id == NULL) {
        return -1;
    }

    StudentNode *current = list->head;
    StudentNode *prev = NULL;

    // Traverse the list while keeping track of the previous node
    while (current != NULL) {
        if (strcmp(current->data.student_id, student_id) == 0) {
            if (prev == NULL) {
                // Deleting the first node (head)
                list->head = current->next;
            } else {
                // Bypass the node to delete
                prev->next = current->next;
            }
            free(current);
            list->count--;
            return 0;
        }
        prev = current;
        current = current->next;
    }

    return -1;
}

// Traverse the linked list sequentially to find a student by ID.
Student *list_find(const StudentList *list, const char *student_id) {
    if (list == NULL || student_id == NULL) {
        return NULL;
    }

    StudentNode *current = list->head;
    while (current != NULL) {
        if (strcmp(current->data.student_id, student_id) == 0) {
            return &current->data;
        }
        current = current->next;
    }

    return NULL;
}

// Traverse and print all students in the linked list.
void list_display(const StudentList *list) {
    if (list == NULL) {
        return;
    }

    printf("--- Student Linked List (%d students) ---\n", list->count);
    StudentNode *current = list->head;
    while (current != NULL) {
        printf("[%s] %s | %s | Sem %d | %s | %s\n",
               current->data.student_id,
               current->data.name,
               current->data.department,
               current->data.semester,
               current->data.email,
               current->data.phone);
        current = current->next;
    }
}

// Free every node in the linked list to prevent memory leaks.
void list_free(StudentList *list) {
    if (list == NULL) {
        return;
    }

    StudentNode *current = list->head;
    while (current != NULL) {
        StudentNode *next_node = current->next;
        free(current);
        current = next_node;
    }

    list->head = NULL;
    list->count = 0;
}
