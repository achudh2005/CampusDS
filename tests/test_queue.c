#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "../backend/booking/queue.h"

static Booking make_booking(int id, const char *student_id, int lab_id) {
    Booking b;
    memset(&b, 0, sizeof(b));
    b.booking_id = id;
    snprintf(b.student_id, sizeof(b.student_id), "%s", student_id);
    b.lab_id = lab_id;
    snprintf(b.lab_name, sizeof(b.lab_name), "Computer Lab %d", lab_id);
    snprintf(b.booking_date, sizeof(b.booking_date), "2026-12-20");
    snprintf(b.time_slot, sizeof(b.time_slot), "09:00 AM - 10:00 AM");
    snprintf(b.status, sizeof(b.status), "Pending");
    return b;
}

int main(void) {
    printf("Running Booking Queue (FIFO) unit tests...\n");

    BookingQueue q;
    initQueue(&q);
    assert(isEmpty(&q) == 1);
    assert(peek(&q) == NULL);

    Booking b1 = make_booking(101, "ST001", 1);
    Booking b2 = make_booking(102, "ST002", 2);
    Booking b3 = make_booking(103, "ST003", 1);

    assert(enqueue(&q, &b1) == 0);
    assert(enqueue(&q, &b2) == 0);
    assert(enqueue(&q, &b3) == 0);
    assert(isEmpty(&q) == 0);
    assert(q.count == 3);

    // Peek should return the first inserted item (b1 = 101)
    const Booking *front = peek(&q);
    assert(front != NULL && front->booking_id == 101);

    displayQueue(&q);

    // Dequeue must follow strict FIFO order: 101, then 102, then 103
    Booking out;
    assert(dequeue(&q, &out) == 0 && out.booking_id == 101);
    assert(dequeue(&q, &out) == 0 && out.booking_id == 102);
    assert(peek(&q)->booking_id == 103);
    assert(dequeue(&q, &out) == 0 && out.booking_id == 103);

    // Empty queue checks
    assert(isEmpty(&q) == 1);
    assert(q.front == NULL && q.rear == NULL);
    assert(dequeue(&q, &out) == -1);

    freeQueue(&q);
    printf("All Booking Queue (FIFO) tests PASSED!\n");
    return 0;
}
