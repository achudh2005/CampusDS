#include "student.h"
#include "linkedlist.h"
#include "hashtable.h"
#include "../common/database.h"
#include "../common/utils.h"
#include "../vendor/cJSON.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// In-memory data structures kept synchronized with SQLite Students table
static StudentList g_student_list;
static StudentHashTable g_student_table;

// Helper to convert a Student struct into a cJSON object.
static cJSON *student_to_json(const Student *s) {
    cJSON *obj = cJSON_CreateObject();
    if (obj == NULL) {
        return NULL;
    }
    cJSON_AddStringToObject(obj, "student_id", s->student_id);
    cJSON_AddStringToObject(obj, "name", s->name);
    cJSON_AddStringToObject(obj, "department", s->department);
    cJSON_AddNumberToObject(obj, "semester", s->semester);
    cJSON_AddStringToObject(obj, "email", s->email);
    cJSON_AddStringToObject(obj, "phone", s->phone);
    return obj;
}

// Helper to safely extract a string field from a cJSON object.
static int get_json_string(const cJSON *root, const char *key, char *dest, size_t dest_size) {
    cJSON *item = cJSON_GetObjectItemCaseSensitive(root, key);
    if (!cJSON_IsString(item) || item->valuestring == NULL) {
        return 0;
    }
    safe_strncpy(dest, item->valuestring, dest_size);
    trim_whitespace(dest);
    return is_non_empty(dest);
}

// Extract "id" parameter from query string like "id=ST001".
static void extract_query_id(const char *query, char *out_id, size_t out_size) {
    out_id[0] = '\0';
    if (query == NULL || query[0] == '\0') {
        return;
    }
    const char *found = strstr(query, "id=");
    if (found == NULL) {
        return;
    }
    found += 3;
    char raw[128] = {0};
    size_t i = 0;
    while (found[i] != '\0' && found[i] != '&' && i + 1 < sizeof(raw)) {
        raw[i] = found[i];
        i++;
    }
    raw[i] = '\0';
    url_decode(raw, out_id, out_size);
    trim_whitespace(out_id);
}

// Load all students from SQLite into the Linked List and Hash Table on startup.
int student_module_init(void) {
    list_init(&g_student_list);
    ht_init(&g_student_table);

    sqlite3 *db = db_get_connection();
    if (db == NULL) {
        return -1;
    }

    const char *sql =
        "SELECT student_id, name, department, semester, email, phone "
        "FROM Students ORDER BY rowid ASC;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "[Student Error] Failed to load students: %s\n", sqlite3_errmsg(db));
        return -1;
    }

    int loaded = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Student s;
        memset(&s, 0, sizeof(s));
        safe_strncpy(s.student_id, (const char *)sqlite3_column_text(stmt, 0), sizeof(s.student_id));
        safe_strncpy(s.name,       (const char *)sqlite3_column_text(stmt, 1), sizeof(s.name));
        safe_strncpy(s.department, (const char *)sqlite3_column_text(stmt, 2), sizeof(s.department));
        s.semester = sqlite3_column_int(stmt, 3);
        safe_strncpy(s.email,      (const char *)sqlite3_column_text(stmt, 4), sizeof(s.email));
        safe_strncpy(s.phone,      (const char *)sqlite3_column_text(stmt, 5), sizeof(s.phone));

        if (list_insert(&g_student_list, &s) == 0 && ht_insert(&g_student_table, &s) == 0) {
            loaded++;
        }
    }

    sqlite3_finalize(stmt);
    printf("[Student] Loaded %d student(s) into Linked List and Hash Table.\n", loaded);
    return 0;
}

// Free all memory allocated for the Linked List and Hash Table.
void student_module_cleanup(void) {
    list_free(&g_student_list);
    ht_free(&g_student_table);
}

// Check if a student ID exists using the Hash Table.
int student_exists(const char *student_id) {
    return ht_search(&g_student_table, student_id) != NULL;
}

// GET /api/students -> Traverse the Linked List and return all students as JSON.
static void handle_get_all_students(SOCKET client_socket) {
    cJSON *root = cJSON_CreateObject();
    cJSON *arr = cJSON_CreateArray();
    if (root == NULL || arr == NULL) {
        cJSON_Delete(root);
        cJSON_Delete(arr);
        send_json_message(client_socket, 500, 0, "Out of memory");
        return;
    }

    // Traverse the singly linked list from head to tail
    StudentNode *current = g_student_list.head;
    while (current != NULL) {
        cJSON *item = student_to_json(&current->data);
        if (item != NULL) {
            cJSON_AddItemToArray(arr, item);
        }
        current = current->next;
    }

    cJSON_AddBoolToObject(root, "success", 1);
    cJSON_AddNumberToObject(root, "count", g_student_list.count);
    cJSON_AddItemToObject(root, "students", arr);

    send_json_object(client_socket, 200, root);
    cJSON_Delete(root);
}

// GET /api/students/search?id=ST001 -> Search using the Hash Table.
static void handle_search_student(SOCKET client_socket, const char *query) {
    char student_id[32] = {0};
    extract_query_id(query, student_id, sizeof(student_id));

    if (!is_non_empty(student_id)) {
        send_json_message(client_socket, 400, 0, "Please provide a Student ID to search");
        return;
    }

    // Lookup in O(1) average time via Hash Table
    Student *found = ht_search(&g_student_table, student_id);
    if (found == NULL) {
        send_json_message(client_socket, 404, 0, "Student not found");
        return;
    }

    cJSON *root = cJSON_CreateObject();
    cJSON *student_obj = student_to_json(found);
    if (root == NULL || student_obj == NULL) {
        cJSON_Delete(root);
        cJSON_Delete(student_obj);
        send_json_message(client_socket, 500, 0, "Out of memory");
        return;
    }

    cJSON_AddBoolToObject(root, "success", 1);
    cJSON_AddItemToObject(root, "student", student_obj);
    send_json_object(client_socket, 200, root);
    cJSON_Delete(root);
}

// POST /api/students -> Register a new student in SQLite, Linked List, and Hash Table.
static void handle_register_student(SOCKET client_socket, const char *body) {
    cJSON *json = cJSON_Parse(body);
    if (json == NULL) {
        send_json_message(client_socket, 400, 0, "Invalid JSON request body");
        return;
    }

    Student s;
    memset(&s, 0, sizeof(s));

    if (!get_json_string(json, "student_id", s.student_id, sizeof(s.student_id)) ||
        !get_json_string(json, "name",       s.name,       sizeof(s.name)) ||
        !get_json_string(json, "department", s.department, sizeof(s.department)) ||
        !get_json_string(json, "email",      s.email,      sizeof(s.email)) ||
        !get_json_string(json, "phone",      s.phone,      sizeof(s.phone))) {
        cJSON_Delete(json);
        send_json_message(client_socket, 400, 0, "All student fields are required");
        return;
    }

    cJSON *sem_item = cJSON_GetObjectItemCaseSensitive(json, "semester");
    if (!cJSON_IsNumber(sem_item)) {
        cJSON_Delete(json);
        send_json_message(client_socket, 400, 0, "Semester must be a valid number");
        return;
    }
    s.semester = sem_item->valueint;
    cJSON_Delete(json);

    if (s.semester < 1 || s.semester > 12) {
        send_json_message(client_socket, 400, 0, "Semester must be between 1 and 12");
        return;
    }
    if (!is_valid_email(s.email)) {
        send_json_message(client_socket, 400, 0, "Please enter a valid email address");
        return;
    }
    if (!is_valid_phone(s.phone)) {
        send_json_message(client_socket, 400, 0, "Phone number must contain 7 to 15 digits");
        return;
    }

    // Check duplicate ID using Hash Table
    if (ht_search(&g_student_table, s.student_id) != NULL) {
        send_json_message(client_socket, 409, 0, "Student ID already exists");
        return;
    }

    // Insert into SQLite using prepared statement
    sqlite3 *db = db_get_connection();
    const char *sql =
        "INSERT INTO Students (student_id, name, department, semester, email, phone) "
        "VALUES (?, ?, ?, ?, ?, ?);";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        send_json_message(client_socket, 500, 0, "Database error preparing student insert");
        return;
    }

    sqlite3_bind_text(stmt, 1, s.student_id, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, s.name,       -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, s.department, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt,  4, s.semester);
    sqlite3_bind_text(stmt, 5, s.email,      -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, s.phone,      -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        if (rc == SQLITE_CONSTRAINT) {
            send_json_message(client_socket, 409, 0, "Student ID already exists");
        } else {
            send_json_message(client_socket, 500, 0, "Failed to save student to database");
        }
        return;
    }

    // Synchronize Linked List and Hash Table
    if (list_insert(&g_student_list, &s) != 0 || ht_insert(&g_student_table, &s) != 0) {
        send_json_message(client_socket, 500, 0, "Saved to DB, but failed to update memory structures");
        return;
    }

    send_json_message(client_socket, 201, 1, "Student registered successfully");
}

// PUT /api/students/{id} -> Update student in SQLite, Linked List, and Hash Table.
static void handle_update_student(SOCKET client_socket, const char *raw_id, const char *body) {
    char student_id[32] = {0};
    url_decode(raw_id, student_id, sizeof(student_id));
    trim_whitespace(student_id);

    if (!is_non_empty(student_id)) {
        send_json_message(client_socket, 400, 0, "Student ID is required");
        return;
    }

    // Verify student exists via Hash Table
    if (ht_search(&g_student_table, student_id) == NULL) {
        send_json_message(client_socket, 404, 0, "Student not found");
        return;
    }

    cJSON *json = cJSON_Parse(body);
    if (json == NULL) {
        send_json_message(client_socket, 400, 0, "Invalid JSON request body");
        return;
    }

    Student s;
    memset(&s, 0, sizeof(s));
    safe_strncpy(s.student_id, student_id, sizeof(s.student_id));

    if (!get_json_string(json, "name",       s.name,       sizeof(s.name)) ||
        !get_json_string(json, "department", s.department, sizeof(s.department)) ||
        !get_json_string(json, "email",      s.email,      sizeof(s.email)) ||
        !get_json_string(json, "phone",      s.phone,      sizeof(s.phone))) {
        cJSON_Delete(json);
        send_json_message(client_socket, 400, 0, "Name, department, email, and phone are required");
        return;
    }

    cJSON *sem_item = cJSON_GetObjectItemCaseSensitive(json, "semester");
    if (!cJSON_IsNumber(sem_item)) {
        cJSON_Delete(json);
        send_json_message(client_socket, 400, 0, "Semester must be a valid number");
        return;
    }
    s.semester = sem_item->valueint;
    cJSON_Delete(json);

    if (s.semester < 1 || s.semester > 12) {
        send_json_message(client_socket, 400, 0, "Semester must be between 1 and 12");
        return;
    }
    if (!is_valid_email(s.email)) {
        send_json_message(client_socket, 400, 0, "Please enter a valid email address");
        return;
    }
    if (!is_valid_phone(s.phone)) {
        send_json_message(client_socket, 400, 0, "Phone number must contain 7 to 15 digits");
        return;
    }

    // Update SQLite using prepared statement
    sqlite3 *db = db_get_connection();
    const char *sql =
        "UPDATE Students SET name = ?, department = ?, semester = ?, email = ?, phone = ? "
        "WHERE student_id = ?;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        send_json_message(client_socket, 500, 0, "Database error preparing student update");
        return;
    }

    sqlite3_bind_text(stmt, 1, s.name,       -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, s.department, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt,  3, s.semester);
    sqlite3_bind_text(stmt, 4, s.email,      -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 5, s.phone,      -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 6, s.student_id, -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        send_json_message(client_socket, 500, 0, "Failed to update student in database");
        return;
    }

    // Synchronize Linked List and Hash Table
    list_update(&g_student_list, &s);
    ht_update(&g_student_table, &s);

    send_json_message(client_socket, 200, 1, "Student updated successfully");
}

// DELETE /api/students/{id} -> Remove student from SQLite, Linked List, and Hash Table.
static void handle_delete_student(SOCKET client_socket, const char *raw_id) {
    char student_id[32] = {0};
    url_decode(raw_id, student_id, sizeof(student_id));
    trim_whitespace(student_id);

    if (!is_non_empty(student_id)) {
        send_json_message(client_socket, 400, 0, "Student ID is required");
        return;
    }

    if (ht_search(&g_student_table, student_id) == NULL) {
        send_json_message(client_socket, 404, 0, "Student not found");
        return;
    }

    sqlite3 *db = db_get_connection();
    const char *sql = "DELETE FROM Students WHERE student_id = ?;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        send_json_message(client_socket, 500, 0, "Database error preparing student delete");
        return;
    }

    sqlite3_bind_text(stmt, 1, student_id, -1, SQLITE_TRANSIENT);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        if (rc == SQLITE_CONSTRAINT) {
            send_json_message(client_socket, 409, 0,
                              "Cannot delete student: existing lab bookings or service requests reference this Student ID");
        } else {
            send_json_message(client_socket, 500, 0, "Failed to delete student from database");
        }
        return;
    }

    // Remove from Linked List and Hash Table
    list_delete(&g_student_list, student_id);
    ht_delete(&g_student_table, student_id);

    send_json_message(client_socket, 200, 1, "Student deleted successfully");
}

// Route dispatcher for /api/students...
int student_handle_api(SOCKET client_socket, const char *method,
                       const char *path, const char *query,
                       const char *body) {
    if (strcmp(path, "/api/students") == 0) {
        if (strcmp(method, "GET") == 0) {
            handle_get_all_students(client_socket);
            return 1;
        }
        if (strcmp(method, "POST") == 0) {
            handle_register_student(client_socket, body);
            return 1;
        }
        send_json_message(client_socket, 405, 0, "Method not allowed");
        return 1;
    }

    if (strcmp(path, "/api/students/search") == 0) {
        if (strcmp(method, "GET") == 0) {
            handle_search_student(client_socket, query);
            return 1;
        }
        send_json_message(client_socket, 405, 0, "Method not allowed");
        return 1;
    }

    if (strncmp(path, "/api/students/", 14) == 0) {
        const char *id_part = path + 14;
        if (strchr(id_part, '/') != NULL) {
            return 0;
        }
        if (strcmp(method, "PUT") == 0) {
            handle_update_student(client_socket, id_part, body);
            return 1;
        }
        if (strcmp(method, "DELETE") == 0) {
            handle_delete_student(client_socket, id_part);
            return 1;
        }
        send_json_message(client_socket, 405, 0, "Method not allowed");
        return 1;
    }

    return 0;
}
