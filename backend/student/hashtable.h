#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "student.h"
#include "../../config/config.h"

/*
 * Hash Table with Separate Chaining for Student Search
 * Key   : student_id (e.g. "ST001")
 * Value : Student record
 *
 * Separate chaining stores a linked list of entries inside each bucket
 * so two different student IDs that hash to the same index can coexist safely.
 */

typedef struct HashNode {
    Student data;
    struct HashNode *next;
} HashNode;

typedef struct StudentHashTable {
    HashNode *buckets[HASH_TABLE_SIZE];
    int count;
} StudentHashTable;

// Initialize all buckets in the hash table to NULL.
void ht_init(StudentHashTable *ht);

// Compute the bucket index (0 to HASH_TABLE_SIZE - 1) for a student ID.
unsigned int ht_hash(const char *student_id);

// Insert a new student into the hash table (or return -1 if duplicate/error).
int ht_insert(StudentHashTable *ht, const Student *student);

// Search for a student by Student ID using the hash table.
// Returns pointer to the Student record, or NULL if not found.
Student *ht_search(const StudentHashTable *ht, const char *student_id);

// Update an existing student's details in the hash table.
// Returns 0 on success, -1 if not found.
int ht_update(StudentHashTable *ht, const Student *student);

// Delete a student from the hash table by Student ID.
// Returns 0 on success, -1 if not found.
int ht_delete(StudentHashTable *ht, const char *student_id);

// Free all nodes across all buckets in the hash table.
void ht_free(StudentHashTable *ht);

#endif // HASHTABLE_H
