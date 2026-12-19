#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "../backend/service/priorityqueue.h"

static ServiceRequest make_req(int id, int priority, const char *created_at, const char *desc) {
    ServiceRequest r;
    memset(&r, 0, sizeof(r));
    r.request_id = id;
    snprintf(r.student_id, sizeof(r.student_id), "ST001");
    snprintf(r.category, sizeof(r.category), "Computer");
    snprintf(r.description, sizeof(r.description), "%s", desc);
    r.priority = priority;
    snprintf(r.status, sizeof(r.status), "Pending");
    snprintf(r.created_at, sizeof(r.created_at), "%s", created_at);
    return r;
}

int main(void) {
    printf("Running Priority Queue (Binary Max Heap) unit tests...\n");

    PriorityQueue pq;
    assert(pq_init(&pq) == 0);
    assert(pq_is_empty(&pq) == 1);
    assert(pq_peek(&pq) == NULL);

    // Insert Low, High, Medium, and another High with earlier timestamp
    ServiceRequest r_low   = make_req(1, 1, "2026-12-16 10:00:00", "Low task");
    ServiceRequest r_high2 = make_req(2, 3, "2026-12-16 10:05:00", "Newer High task");
    ServiceRequest r_med1  = make_req(3, 2, "2026-12-16 10:01:00", "Older Medium task");
    ServiceRequest r_high1 = make_req(4, 3, "2026-12-16 09:55:00", "Older High task");
    ServiceRequest r_med2  = make_req(5, 2, "2026-12-16 10:02:00", "Newer Medium task");

    assert(pq_insert(&pq, &r_low) == 0);
    assert(pq_insert(&pq, &r_high2) == 0);
    assert(pq_insert(&pq, &r_med1) == 0);
    assert(pq_insert(&pq, &r_high1) == 0);
    assert(pq_insert(&pq, &r_med2) == 0);
    assert(pq.size == 5);

    // Highest priority + oldest timestamp must be at root (r_high1, id 4)
    assert(pq_peek(&pq)->request_id == 4);

    // Extract in exact priority + FIFO tie-break order: 4 -> 2 -> 3 -> 5 -> 1
    ServiceRequest out;
    assert(pq_extract_max(&pq, &out) == 0 && out.request_id == 4);
    assert(pq_extract_max(&pq, &out) == 0 && out.request_id == 2);
    assert(pq_extract_max(&pq, &out) == 0 && out.request_id == 3);
    assert(pq_extract_max(&pq, &out) == 0 && out.request_id == 5);
    assert(pq_extract_max(&pq, &out) == 0 && out.request_id == 1);
    assert(pq_is_empty(&pq) == 1);

    // Test pq_remove_by_id
    assert(pq_insert(&pq, &r_low) == 0);
    assert(pq_insert(&pq, &r_med1) == 0);
    assert(pq_remove_by_id(&pq, 3) == 0);
    assert(pq.size == 1);
    assert(pq_peek(&pq)->request_id == 1);

    pq_free(&pq);
    printf("All Priority Queue (Binary Max Heap) tests PASSED!\n");
    return 0;
}
