#include "queue.h"
#include <stdio.h>
#include <stdlib.h>

// Initialize front and rear pointers to NULL for an empty queue.
void initQueue(BookingQueue *q) {
    if (q == NULL) {
        return;
    }
    q->front = NULL;
    q->rear = NULL;
    q->count = 0;
}

// Check if the queue has no elements.
int isEmpty(const BookingQueue *q) {
    return (q == NULL || q->front == NULL);
}

/*
 * enqueue() - Insert at the REAR of the queue.
 * In FIFO (First In, First Out), every newly submitted booking joins the back
 * of the line so earlier requests are always processed first.
 */
int enqueue(BookingQueue *q, const Booking *booking) {
    if (q == NULL || booking == NULL) {
        return -1;
    }

    QueueNode *new_node = (QueueNode *)malloc(sizeof(QueueNode));
    if (new_node == NULL) {
        fprintf(stderr, "[Queue Error] Memory allocation failed.\n");
        return -1;
    }

    new_node->data = *booking;
    new_node->next = NULL;

    if (q->rear == NULL) {
        // Queue was empty: both front and rear point to the new node
        q->front = new_node;
        q->rear = new_node;
    } else {
        // Attach the new node after the current rear and move rear forward
        q->rear->next = new_node;
        q->rear = new_node;
    }

    q->count++;
    return 0;
}

/*
 * dequeue() - Remove from the FRONT of the queue.
 * Returns the oldest pending booking request so it can be approved or rejected.
 */
int dequeue(BookingQueue *q, Booking *out_booking) {
    if (isEmpty(q)) {
        return -1;
    }

    QueueNode *temp = q->front;
    if (out_booking != NULL) {
        *out_booking = temp->data;
    }

    q->front = q->front->next;
    if (q->front == NULL) {
        // Queue became empty: reset rear pointer as well
        q->rear = NULL;
    }

    free(temp);
    q->count--;
    return 0;
}

// Return a read-only pointer to the front booking without removing it.
const Booking *peek(const BookingQueue *q) {
    if (isEmpty(q)) {
        return NULL;
    }
    return &q->front->data;
}

// Print all items currently waiting in the FIFO queue.
void displayQueue(const BookingQueue *q) {
    if (q == NULL) {
        return;
    }
    printf("--- Pending Booking Queue (%d items, Front -> Rear) ---\n", q->count);
    QueueNode *current = q->front;
    while (current != NULL) {
        printf("Booking #%d | Student: %s | Lab %d (%s) | %s %s\n",
               current->data.booking_id,
               current->data.student_id,
               current->data.lab_id,
               current->data.lab_name,
               current->data.booking_date,
               current->data.time_slot);
        current = current->next;
    }
}

// Free every node in the queue.
void freeQueue(BookingQueue *q) {
    if (q == NULL) {
        return;
    }
    QueueNode *current = q->front;
    while (current != NULL) {
        QueueNode *next_node = current->next;
        free(current);
        current = next_node;
    }
    q->front = NULL;
    q->rear = NULL;
    q->count = 0;
}
