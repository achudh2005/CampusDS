#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "../backend/student/linkedlist.h"

static Student make_student(const char *id, const char *name, int sem) {
    Student s;
    memset(&s, 0, sizeof(s));
    snprintf(s.student_id, sizeof(s.student_id), "%s", id);
    snprintf(s.name, sizeof(s.name), "%s", name);
    snprintf(s.department, sizeof(s.department), "MCA");
    s.semester = sem;
    snprintf(s.email, sizeof(s.email), "%s@campus.edu", id);
    snprintf(s.phone, sizeof(s.phone), "9876543210");
    return s;
}

int main(void) {
    printf("Running Linked List unit tests...\n");

    StudentList list;
    list_init(&list);
    assert(list.head == NULL);
    assert(list.count == 0);

    Student s1 = make_student("ST001", "Aarav", 1);
    Student s2 = make_student("ST002", "Diya", 2);
    Student s3 = make_student("ST003", "Kiran", 3);

    // Insert students
    assert(list_insert(&list, &s1) == 0);
    assert(list_insert(&list, &s2) == 0);
    assert(list_insert(&list, &s3) == 0);
    assert(list.count == 3);

    // Reject duplicate student_id
    assert(list_insert(&list, &s2) == -1);
    assert(list.count == 3);

    // Find student
    Student *found = list_find(&list, "ST002");
    assert(found != NULL);
    assert(strcmp(found->name, "Diya") == 0);
    assert(list_find(&list, "ST999") == NULL);

    // Update student
    Student s2_updated = make_student("ST002", "Diya Sharma", 4);
    assert(list_update(&list, &s2_updated) == 0);
    found = list_find(&list, "ST002");
    assert(found != NULL && strcmp(found->name, "Diya Sharma") == 0 && found->semester == 4);

    // Display traversal
    list_display(&list);

    // Delete head, middle, tail, and non-existent
    assert(list_delete(&list, "ST003") == 0);
    assert(list.count == 2);
    assert(list_find(&list, "ST003") == NULL);

    assert(list_delete(&list, "ST001") == 0);
    assert(list.count == 1);

    assert(list_delete(&list, "ST999") == -1);
    assert(list.count == 1);

    assert(list_delete(&list, "ST002") == 0);
    assert(list.count == 0);
    assert(list.head == NULL);

    list_free(&list);
    printf("All Linked List tests PASSED!\n");
    return 0;
}
