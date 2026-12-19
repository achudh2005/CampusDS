#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "../backend/student/hashtable.h"

static Student make_student(const char *id, const char *name) {
    Student s;
    memset(&s, 0, sizeof(s));
    snprintf(s.student_id, sizeof(s.student_id), "%s", id);
    snprintf(s.name, sizeof(s.name), "%s", name);
    snprintf(s.department, sizeof(s.department), "MCA");
    s.semester = 2;
    snprintf(s.email, sizeof(s.email), "%s@campus.edu", id);
    snprintf(s.phone, sizeof(s.phone), "9876543210");
    return s;
}

int main(void) {
    printf("Running Hash Table unit tests...\n");

    StudentHashTable ht;
    ht_init(&ht);
    assert(ht.count == 0);

    // Insert more than HASH_TABLE_SIZE entries to guarantee separate chaining collisions
    for (int i = 1; i <= 150; i++) {
        char id[32];
        char name[64];
        snprintf(id, sizeof(id), "ST%03d", i);
        snprintf(name, sizeof(name), "Student %d", i);
        Student s = make_student(id, name);
        assert(ht_insert(&ht, &s) == 0);
    }
    assert(ht.count == 150);

    // Reject duplicate insert
    Student dup = make_student("ST050", "Duplicate");
    assert(ht_insert(&ht, &dup) == -1);

    // Search existing and missing keys
    Student *found = ht_search(&ht, "ST001");
    assert(found != NULL && strcmp(found->name, "Student 1") == 0);

    found = ht_search(&ht, "ST150");
    assert(found != NULL && strcmp(found->name, "Student 150") == 0);

    assert(ht_search(&ht, "ST999") == NULL);

    // Update entry
    Student upd = make_student("ST075", "Updated Student 75");
    assert(ht_update(&ht, &upd) == 0);
    found = ht_search(&ht, "ST075");
    assert(found != NULL && strcmp(found->name, "Updated Student 75") == 0);

    // Delete entry and verify removal even in colliding chains
    assert(ht_delete(&ht, "ST075") == 0);
    assert(ht.count == 149);
    assert(ht_search(&ht, "ST075") == NULL);
    assert(ht_delete(&ht, "ST075") == -1);

    ht_free(&ht);
    assert(ht.count == 0);
    printf("All Hash Table tests PASSED!\n");
    return 0;
}
