#include "priorityqueue.h"
#include "../../config/config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Priority Comparison Rule:
 *   1. Higher numeric priority wins: High (3) > Medium (2) > Low (1).
 *   2. If two requests have the SAME priority, the older request wins
 *      (earlier created_at timestamp, and smaller request_id as tie-breaker).
 * Returns 1 if request 'a' has higher priority than request 'b', 0 otherwise.
 */
static int has_higher_priority(const ServiceRequest *a, const ServiceRequest *b) {
    if (a->priority != b->priority) {
        return a->priority > b->priority;
    }

    // Equal priority: earlier submission timestamp comes first
    int time_cmp = strcmp(a->created_at, b->created_at);
    if (time_cmp != 0) {
        return time_cmp < 0;
    }

    // Same second: smaller auto-incremented request_id is older
    return a->request_id < b->request_id;
}

// Swap two ServiceRequest items in the heap array.
static void swap_requests(ServiceRequest *a, ServiceRequest *b) {
    ServiceRequest temp = *a;
    *a = *b;
    *b = temp;
}

// Initialize the Binary Max Heap with INITIAL_HEAP_CAPACITY slots.
int pq_init(PriorityQueue *pq) {
    if (pq == NULL) {
        return -1;
    }
    pq->items = (ServiceRequest *)malloc(sizeof(ServiceRequest) * INITIAL_HEAP_CAPACITY);
    if (pq->items == NULL) {
        fprintf(stderr, "[PriorityQueue Error] Memory allocation failed.\n");
        pq->size = 0;
        pq->capacity = 0;
        return -1;
    }
    pq->size = 0;
    pq->capacity = INITIAL_HEAP_CAPACITY;
    return 0;
}

// Return 1 if heap has no elements, 0 otherwise.
int pq_is_empty(const PriorityQueue *pq) {
    return (pq == NULL || pq->size == 0);
}

/*
 * heapifyUp() - Used after insertion.
 * Compares the newly added element at 'index' with its parent.
 * If the child has higher priority than its parent, they are swapped,
 * repeating upward until the Max Heap property is restored.
 */
void pq_heapify_up(PriorityQueue *pq, int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (has_higher_priority(&pq->items[index], &pq->items[parent])) {
            swap_requests(&pq->items[index], &pq->items[parent]);
            index = parent;
        } else {
            break;
        }
    }
}

/*
 * heapifyDown() - Used after extraction.
 * Compares the element at 'index' with its left and right children.
 * If either child has higher priority, swaps with the highest-priority child
 * and continues downward until the Max Heap property is restored.
 */
void pq_heapify_down(PriorityQueue *pq, int index) {
    while (1) {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int best = index;

        if (left < pq->size && has_higher_priority(&pq->items[left], &pq->items[best])) {
            best = left;
        }
        if (right < pq->size && has_higher_priority(&pq->items[right], &pq->items[best])) {
            best = right;
        }

        if (best != index) {
            swap_requests(&pq->items[index], &pq->items[best]);
            index = best;
        } else {
            break;
        }
    }
}

/*
 * insert() - Add a new request to the end of the heap array,
 * grow capacity if needed, then bubble it up using pq_heapify_up().
 */
int pq_insert(PriorityQueue *pq, const ServiceRequest *req) {
    if (pq == NULL || req == NULL) {
        return -1;
    }

    // Grow array dynamically if full
    if (pq->size >= pq->capacity) {
        int new_capacity = (pq->capacity > 0) ? pq->capacity * 2 : INITIAL_HEAP_CAPACITY;
        ServiceRequest *resized = (ServiceRequest *)realloc(
            pq->items, sizeof(ServiceRequest) * (size_t)new_capacity);
        if (resized == NULL) {
            fprintf(stderr, "[PriorityQueue Error] Failed to expand heap capacity.\n");
            return -1;
        }
        pq->items = resized;
        pq->capacity = new_capacity;
    }

    pq->items[pq->size] = *req;
    pq_heapify_up(pq, pq->size);
    pq->size++;
    return 0;
}

/*
 * extractMax() - Remove and return the highest-priority request (index 0).
 * Moves the last element to index 0, shrinks size, and restores heap order
 * downward using pq_heapify_down().
 */
int pq_extract_max(PriorityQueue *pq, ServiceRequest *out_req) {
    if (pq_is_empty(pq)) {
        return -1;
    }

    if (out_req != NULL) {
        *out_req = pq->items[0];
    }

    pq->size--;
    if (pq->size > 0) {
        pq->items[0] = pq->items[pq->size];
        pq_heapify_down(pq, 0);
    }

    return 0;
}

// Peek at the highest-priority request (root of the Max Heap) without removing it.
const ServiceRequest *pq_peek(const PriorityQueue *pq) {
    if (pq_is_empty(pq)) {
        return NULL;
    }
    return &pq->items[0];
}

// Remove a pending request by its ID if it is completed directly.
int pq_remove_by_id(PriorityQueue *pq, int request_id) {
    if (pq_is_empty(pq)) {
        return -1;
    }

    int target_index = -1;
    for (int i = 0; i < pq->size; i++) {
        if (pq->items[i].request_id == request_id) {
            target_index = i;
            break;
        }
    }

    if (target_index == -1) {
        return -1;
    }

    pq->size--;
    if (target_index < pq->size) {
        pq->items[target_index] = pq->items[pq->size];
        pq_heapify_up(pq, target_index);
        pq_heapify_down(pq, target_index);
    }

    return 0;
}

// Free heap memory cleanly.
void pq_free(PriorityQueue *pq) {
    if (pq == NULL) {
        return;
    }
    if (pq->items != NULL) {
        free(pq->items);
        pq->items = NULL;
    }
    pq->size = 0;
    pq->capacity = 0;
}
