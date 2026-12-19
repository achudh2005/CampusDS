#ifndef QUEUE_H
#define QUEUE_H

#include "booking.h"

/*
 * Linked-List Queue (FIFO: First In, First Out)
 * New booking requests are inserted at the rear pointer.
 * Pending booking requests are processed (removed) from the front pointer.
 */

typedef struct QueueNode {
    Booking data;
    struct QueueNode *next;
} QueueNode;

typedef struct BookingQueue {
    QueueNode *front;
    QueueNode *rear;
    int count;
} BookingQueue;

// Initialize an empty queue with front = NULL and rear = NULL.
void initQueue(BookingQueue *q);

// Return 1 if the queue is empty, 0 otherwise.
int isEmpty(const BookingQueue *q);

// Add a new booking request to the rear of the queue (FIFO).
// Returns 0 on success, -1 on memory allocation failure.
int enqueue(BookingQueue *q, const Booking *booking);

// Remove the oldest booking request from the front of the queue.
// Copies the removed booking into out_booking if non-NULL.
// Returns 0 on success, -1 if the queue is empty.
int dequeue(BookingQueue *q, Booking *out_booking);

// View the booking at the front of the queue without removing it.
// Returns NULL if the queue is empty.
const Booking *peek(const BookingQueue *q);

// Print all pending bookings in the queue from front to rear.
void displayQueue(const BookingQueue *q);

// Free all nodes in the queue.
void freeQueue(BookingQueue *q);

#endif // QUEUE_H
