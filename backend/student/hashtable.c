#include "hashtable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Initialize every bucket pointer to NULL.
void ht_init(StudentHashTable *ht) {
    if (ht == NULL) {
        return;
    }
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        ht->buckets[i] = NULL;
    }
    ht->count = 0;
}

/*
 * Hash Function (Polynomial Rolling Hash / djb2 variant)
 * Converts a string key (student_id) into a bucket index between 0 and HASH_TABLE_SIZE - 1.
 * Multiplying by 31 spreads similar IDs (like ST001, ST002, ST003) across different buckets.
 * Taking modulo HASH_TABLE_SIZE (a prime number, 101) keeps the index within array bounds.
 */
unsigned int ht_hash(const char *student_id) {
    unsigned long hash = 5381;
    if (student_id == NULL) {
        return 0;
    }
    for (size_t i = 0; student_id[i] != '\0'; i++) {
        hash = ((hash << 5) + hash) + (unsigned char)student_id[i]; // hash * 33 + char
    }
    return (unsigned int)(hash % HASH_TABLE_SIZE);
}

/*
 * Insert a student into the hash table using Separate Chaining.
 * If another student already occupies the bucket, the new node is linked
 * at the front of that bucket's chain (head insertion).
 */
int ht_insert(StudentHashTable *ht, const Student *student) {
    if (ht == NULL || student == NULL) {
        return -1;
    }

    unsigned int index = ht_hash(student->student_id);

    // Check chain in this bucket to avoid inserting duplicate student_id
    HashNode *existing = ht->buckets[index];
    while (existing != NULL) {
        if (strcmp(existing->data.student_id, student->student_id) == 0) {
            return -1;
        }
        existing = existing->next;
    }

    HashNode *new_node = (HashNode *)malloc(sizeof(HashNode));
    if (new_node == NULL) {
        fprintf(stderr, "[HashTable Error] Memory allocation failed.\n");
        return -1;
    }

    new_node->data = *student;
    // Link new node to the front of the bucket's chain (handles collisions cleanly)
    new_node->next = ht->buckets[index];
    ht->buckets[index] = new_node;
    ht->count++;

    return 0;
}

// Search for a student by computing the hash bucket and walking only that bucket's chain.
// Average time complexity is O(1).
Student *ht_search(const StudentHashTable *ht, const char *student_id) {
    if (ht == NULL || student_id == NULL) {
        return NULL;
    }

    unsigned int index = ht_hash(student_id);
    HashNode *current = ht->buckets[index];

    while (current != NULL) {
        if (strcmp(current->data.student_id, student_id) == 0) {
            return &current->data;
        }
        current = current->next;
    }

    return NULL;
}

// Update an existing student's fields inside the hash table.
int ht_update(StudentHashTable *ht, const Student *student) {
    if (ht == NULL || student == NULL) {
        return -1;
    }

    Student *found = ht_search(ht, student->student_id);
    if (found == NULL) {
        return -1;
    }

    *found = *student;
    return 0;
}

// Delete a student entry from the bucket's chain and free its memory.
int ht_delete(StudentHashTable *ht, const char *student_id) {
    if (ht == NULL || student_id == NULL) {
        return -1;
    }

    unsigned int index = ht_hash(student_id);
    HashNode *current = ht->buckets[index];
    HashNode *prev = NULL;

    while (current != NULL) {
        if (strcmp(current->data.student_id, student_id) == 0) {
            if (prev == NULL) {
                ht->buckets[index] = current->next;
            } else {
                prev->next = current->next;
            }
            free(current);
            ht->count--;
            return 0;
        }
        prev = current;
        current = current->next;
    }

    return -1;
}

// Free all chained nodes across all buckets.
void ht_free(StudentHashTable *ht) {
    if (ht == NULL) {
        return;
    }

    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        HashNode *current = ht->buckets[i];
        while (current != NULL) {
            HashNode *next_node = current->next;
            free(current);
            current = next_node;
        }
        ht->buckets[i] = NULL;
    }
    ht->count = 0;
}
