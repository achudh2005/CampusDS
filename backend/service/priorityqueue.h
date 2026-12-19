#ifndef PRIORITYQUEUE_H
#define PRIORITYQUEUE_H

#include "service.h"

/*
 * Priority Queue implemented using a Binary Max Heap
 *
 * A Binary Heap is a complete binary tree stored inside a flat array:
 *   - Parent of index i      : (i - 1) / 2
 *   - Left child of index i  : 2 * i + 1
 *   - Right child of index i : 2 * i + 2
 *
 * Why a Max Heap?
 *   Because the element with the highest priority always sits at the root (index 0),
 *   allowing O(1) inspection (peek) and O(log n) removal (extractMax).
 */

typedef struct PriorityQueue {
    ServiceRequest *items;
    int size;
    int capacity;
} PriorityQueue;

// Initialize the Binary Max Heap with an initial capacity.
// Returns 0 on success, -1 on memory allocation failure.
int pq_init(PriorityQueue *pq);

// Return 1 if the priority queue is empty, 0 otherwise.
int pq_is_empty(const PriorityQueue *pq);

// Insert a new service request into the Max Heap and restore heap order (heapifyUp).
// Returns 0 on success, -1 on error.
int pq_insert(PriorityQueue *pq, const ServiceRequest *req);

// Extract the highest-priority service request (root) and restore heap order (heapifyDown).
// Returns 0 on success, -1 if the heap is empty.
int pq_extract_max(PriorityQueue *pq, ServiceRequest *out_req);

// View the highest-priority request at the root without removing it.
// Returns NULL if the heap is empty.
const ServiceRequest *pq_peek(const PriorityQueue *pq);

// Restore Max Heap property upward from index i after insertion.
void pq_heapify_up(PriorityQueue *pq, int index);

// Restore Max Heap property downward from index i after extraction/removal.
void pq_heapify_down(PriorityQueue *pq, int index);

// Remove a specific request by request_id (e.g. if completed directly).
// Returns 0 if found and removed, -1 if not present in the heap.
int pq_remove_by_id(PriorityQueue *pq, int request_id);

// Free all memory allocated for the heap array.
void pq_free(PriorityQueue *pq);

#endif // PRIORITYQUEUE_H
