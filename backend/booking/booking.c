#include "booking.h"
#include "queue.h"
#include "../student/student.h"
#include "../common/database.h"
#include "../common/utils.h"
#include "../vendor/cJSON.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// FIFO Queue storing all currently Pending booking requests
static BookingQueue g_pending_queue;

// Convert a Booking struct into a cJSON object.
static cJSON *booking_to_json(const Booking *b) {
    cJSON *obj = cJSON_CreateObject();
    if (obj == NULL) {
        return NULL;
    }
    cJSON_AddNumberToObject(obj, "booking_id", b->booking_id);
    cJSON_AddStringToObject(obj, "student_id", b->student_id);
    cJSON_AddNumberToObject(obj, "lab_id", b->lab_id);
    cJSON_AddStringToObject(obj, "lab_name", b->lab_name);
    cJSON_AddStringToObject(obj, "booking_date", b->booking_date);
    cJSON_AddStringToObject(obj, "time_slot", b->time_slot);
    cJSON_AddStringToObject(obj, "status", b->status);
    cJSON_AddStringToObject(obj, "created_at", b->created_at);
    return obj;
}

// Helper to safely extract a trimmed non-empty string from JSON.
static int get_json_str(const cJSON *root, const char *key, char *dest, size_t dest_size) {
    cJSON *item = cJSON_GetObjectItemCaseSensitive(root, key);
    if (!cJSON_IsString(item) || item->valuestring == NULL) {
        return 0;
    }
    safe_strncpy(dest, item->valuestring, dest_size);
    trim_whitespace(dest);
    return is_non_empty(dest);
}

// Load all Pending bookings from SQLite into the FIFO Queue at server startup.
int booking_module_init(void) {
    initQueue(&g_pending_queue);

    sqlite3 *db = db_get_connection();
    if (db == NULL) {
        return -1;
    }

    const char *sql =
        "SELECT b.booking_id, b.student_id, b.lab_id, l.lab_name, "
        "       b.booking_date, b.time_slot, b.status, b.created_at "
        "FROM Bookings b "
        "JOIN Laboratories l ON b.lab_id = l.lab_id "
        "WHERE b.status = 'Pending' "
        "ORDER BY b.booking_id ASC;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "[Booking Error] Failed to load pending bookings: %s\n", sqlite3_errmsg(db));
        return -1;
    }

    int loaded = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Booking b;
        memset(&b, 0, sizeof(b));
        b.booking_id = sqlite3_column_int(stmt, 0);
        safe_strncpy(b.student_id,   (const char *)sqlite3_column_text(stmt, 1), sizeof(b.student_id));
        b.lab_id = sqlite3_column_int(stmt, 2);
        safe_strncpy(b.lab_name,     (const char *)sqlite3_column_text(stmt, 3), sizeof(b.lab_name));
        safe_strncpy(b.booking_date, (const char *)sqlite3_column_text(stmt, 4), sizeof(b.booking_date));
        safe_strncpy(b.time_slot,    (const char *)sqlite3_column_text(stmt, 5), sizeof(b.time_slot));
        safe_strncpy(b.status,       (const char *)sqlite3_column_text(stmt, 6), sizeof(b.status));
        safe_strncpy(b.created_at,   (const char *)sqlite3_column_text(stmt, 7), sizeof(b.created_at));

        if (enqueue(&g_pending_queue, &b) == 0) {
            loaded++;
        }
    }

    sqlite3_finalize(stmt);
    printf("[Booking] Loaded %d pending booking(s) into FIFO Queue.\n", loaded);
    return 0;
}

// Free all nodes in the pending booking queue.
void booking_module_cleanup(void) {
    freeQueue(&g_pending_queue);
}

// Check if a laboratory exists by lab_id and retrieve its lab_name.
static int get_lab_name(int lab_id, char *out_name, size_t out_size) {
    sqlite3 *db = db_get_connection();
    const char *sql = "SELECT lab_name FROM Laboratories WHERE lab_id = ?;";
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        return 0;
    }
    sqlite3_bind_int(stmt, 1, lab_id);

    int found = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        safe_strncpy(out_name, (const char *)sqlite3_column_text(stmt, 0), out_size);
        found = 1;
    }
    sqlite3_finalize(stmt);
    return found;
}

// Check if an active booking (Pending or Approved) already exists for the same lab, date, and slot.
static int has_booking_conflict(int lab_id, const char *date, const char *slot,
                                int exclude_booking_id, int only_approved) {
    sqlite3 *db = db_get_connection();
    const char *sql = only_approved
        ? "SELECT COUNT(*) FROM Bookings WHERE lab_id = ? AND booking_date = ? AND time_slot = ? AND status = 'Approved' AND booking_id != ?;"
        : "SELECT COUNT(*) FROM Bookings WHERE lab_id = ? AND booking_date = ? AND time_slot = ? AND status IN ('Pending', 'Approved') AND booking_id != ?;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        return 1;
    }

    sqlite3_bind_int(stmt, 1, lab_id);
    sqlite3_bind_text(stmt, 2, date, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, slot, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 4, exclude_booking_id);

    int count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        count = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);
    return count > 0;
}

// GET /api/labs -> Return all laboratories with active booking counts.
static void handle_get_labs(SOCKET client_socket) {
    sqlite3 *db = db_get_connection();
    const char *sql =
        "SELECT l.lab_id, l.lab_name, l.location, l.capacity, "
        "       (SELECT COUNT(*) FROM Bookings b WHERE b.lab_id = l.lab_id AND b.status IN ('Pending', 'Approved')) AS active_count "
        "FROM Laboratories l ORDER BY l.lab_id ASC;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        send_json_message(client_socket, 500, 0, "Failed to query laboratories");
        return;
    }

    cJSON *root = cJSON_CreateObject();
    cJSON *arr = cJSON_CreateArray();
    if (root == NULL || arr == NULL) {
        sqlite3_finalize(stmt);
        cJSON_Delete(root);
        cJSON_Delete(arr);
        send_json_message(client_socket, 500, 0, "Out of memory");
        return;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        cJSON *lab = cJSON_CreateObject();
        if (lab == NULL) continue;

        int active_count = sqlite3_column_int(stmt, 4);
        cJSON_AddNumberToObject(lab, "lab_id", sqlite3_column_int(stmt, 0));
        cJSON_AddStringToObject(lab, "lab_name", (const char *)sqlite3_column_text(stmt, 1));
        cJSON_AddStringToObject(lab, "location", (const char *)sqlite3_column_text(stmt, 2));
        cJSON_AddNumberToObject(lab, "capacity", sqlite3_column_int(stmt, 3));
        cJSON_AddNumberToObject(lab, "active_bookings", active_count);
        cJSON_AddStringToObject(lab, "availability", "Available");

        cJSON_AddItemToArray(arr, lab);
    }
    sqlite3_finalize(stmt);

    cJSON_AddBoolToObject(root, "success", 1);
    cJSON_AddItemToObject(root, "labs", arr);
    send_json_object(client_socket, 200, root);
    cJSON_Delete(root);
}

// GET /api/bookings -> Return all bookings plus the front-of-queue booking for FIFO processing.
static void handle_get_bookings(SOCKET client_socket) {
    sqlite3 *db = db_get_connection();
    const char *sql =
        "SELECT b.booking_id, b.student_id, b.lab_id, l.lab_name, "
        "       b.booking_date, b.time_slot, b.status, b.created_at "
        "FROM Bookings b "
        "JOIN Laboratories l ON b.lab_id = l.lab_id "
        "ORDER BY b.booking_id ASC;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        send_json_message(client_socket, 500, 0, "Failed to query bookings");
        return;
    }

    cJSON *root = cJSON_CreateObject();
    cJSON *arr = cJSON_CreateArray();
    if (root == NULL || arr == NULL) {
        sqlite3_finalize(stmt);
        cJSON_Delete(root);
        cJSON_Delete(arr);
        send_json_message(client_socket, 500, 0, "Out of memory");
        return;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW) {
        Booking b;
        memset(&b, 0, sizeof(b));
        b.booking_id = sqlite3_column_int(stmt, 0);
        safe_strncpy(b.student_id,   (const char *)sqlite3_column_text(stmt, 1), sizeof(b.student_id));
        b.lab_id = sqlite3_column_int(stmt, 2);
        safe_strncpy(b.lab_name,     (const char *)sqlite3_column_text(stmt, 3), sizeof(b.lab_name));
        safe_strncpy(b.booking_date, (const char *)sqlite3_column_text(stmt, 4), sizeof(b.booking_date));
        safe_strncpy(b.time_slot,    (const char *)sqlite3_column_text(stmt, 5), sizeof(b.time_slot));
        safe_strncpy(b.status,       (const char *)sqlite3_column_text(stmt, 6), sizeof(b.status));
        safe_strncpy(b.created_at,   (const char *)sqlite3_column_text(stmt, 7), sizeof(b.created_at));

        cJSON *item = booking_to_json(&b);
        if (item != NULL) {
            cJSON_AddItemToArray(arr, item);
        }
    }
    sqlite3_finalize(stmt);

    cJSON_AddBoolToObject(root, "success", 1);
    cJSON_AddNumberToObject(root, "pending_count", g_pending_queue.count);

    // Expose the front of the FIFO queue so the UI shows which booking is next
    const Booking *front_booking = peek(&g_pending_queue);
    if (front_booking != NULL) {
        cJSON_AddNumberToObject(root, "next_pending_id", front_booking->booking_id);
        cJSON *next_obj = booking_to_json(front_booking);
        if (next_obj != NULL) {
            cJSON_AddItemToObject(root, "next_pending", next_obj);
        }
    } else {
        cJSON_AddNullToObject(root, "next_pending_id");
        cJSON_AddNullToObject(root, "next_pending");
    }

    cJSON_AddItemToObject(root, "bookings", arr);
    send_json_object(client_socket, 200, root);
    cJSON_Delete(root);
}

// POST /api/bookings -> Validate request, prevent conflict, save to SQLite, and enqueue.
static void handle_create_booking(SOCKET client_socket, const char *body) {
    cJSON *json = cJSON_Parse(body);
    if (json == NULL) {
        send_json_message(client_socket, 400, 0, "Invalid JSON request body");
        return;
    }

    Booking b;
    memset(&b, 0, sizeof(b));

    if (!get_json_str(json, "student_id",   b.student_id,   sizeof(b.student_id)) ||
        !get_json_str(json, "booking_date", b.booking_date, sizeof(b.booking_date)) ||
        !get_json_str(json, "time_slot",    b.time_slot,    sizeof(b.time_slot))) {
        cJSON_Delete(json);
        send_json_message(client_socket, 400, 0, "Student ID, booking date, and time slot are required");
        return;
    }

    cJSON *lab_item = cJSON_GetObjectItemCaseSensitive(json, "lab_id");
    if (!cJSON_IsNumber(lab_item) || lab_item->valueint <= 0) {
        cJSON_Delete(json);
        send_json_message(client_socket, 400, 0, "Please select a valid laboratory");
        return;
    }
    b.lab_id = lab_item->valueint;
    cJSON_Delete(json);

    // 1. Validate student exists using Hash Table lookup
    if (!student_exists(b.student_id)) {
        send_json_message(client_socket, 404, 0, "Student ID not found. Register the student first.");
        return;
    }

    // 2. Validate laboratory exists
    if (!get_lab_name(b.lab_id, b.lab_name, sizeof(b.lab_name))) {
        send_json_message(client_socket, 404, 0, "Selected laboratory does not exist");
        return;
    }

    // 3. Validate date format (YYYY-MM-DD)
    if (!is_valid_date(b.booking_date)) {
        send_json_message(client_socket, 400, 0, "Booking date must be in YYYY-MM-DD format");
        return;
    }

    // 4. Prevent conflicting active bookings (Pending or Approved) for same lab, date, and slot
    if (has_booking_conflict(b.lab_id, b.booking_date, b.time_slot, -1, 0)) {
        send_json_message(client_socket, 409, 0,
                          "Conflict: This laboratory is already booked or has a pending request for the selected date and time slot");
        return;
    }

    // 5. Insert booking into SQLite
    sqlite3 *db = db_get_connection();
    const char *sql =
        "INSERT INTO Bookings (student_id, lab_id, booking_date, time_slot, status) "
        "VALUES (?, ?, ?, ?, 'Pending');";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        send_json_message(client_socket, 500, 0, "Database error preparing booking insert");
        return;
    }

    sqlite3_bind_text(stmt, 1, b.student_id,   -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt,  2, b.lab_id);
    sqlite3_bind_text(stmt, 3, b.booking_date, -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, b.time_slot,    -1, SQLITE_TRANSIENT);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        if (rc == SQLITE_CONSTRAINT) {
            send_json_message(client_socket, 409, 0, "Booking conflict detected");
        } else {
            send_json_message(client_socket, 500, 0, "Failed to save booking to database");
        }
        return;
    }

    b.booking_id = (int)sqlite3_last_insert_rowid(db);
    safe_strncpy(b.status, "Pending", sizeof(b.status));
    safe_strncpy(b.created_at, "Just now", sizeof(b.created_at));

    // Fetch exact created_at timestamp from SQLite
    const char *ts_sql = "SELECT created_at FROM Bookings WHERE booking_id = ?;";
    if (sqlite3_prepare_v2(db, ts_sql, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, b.booking_id);
        if (sqlite3_step(stmt) == SQLITE_ROW && sqlite3_column_text(stmt, 0) != NULL) {
            safe_strncpy(b.created_at, (const char *)sqlite3_column_text(stmt, 0), sizeof(b.created_at));
        }
        sqlite3_finalize(stmt);
    }

    // 6. Enqueue pending booking into the FIFO Queue
    if (enqueue(&g_pending_queue, &b) != 0) {
        send_json_message(client_socket, 500, 0, "Saved to DB, but failed to enqueue booking");
        return;
    }

    send_json_message(client_socket, 201, 1, "Booking request submitted and added to FIFO queue");
}

// Process the front booking in the FIFO Queue (approve = 1, reject = 0).
static void handle_process_booking(SOCKET client_socket, int booking_id, int approve) {
    if (isEmpty(&g_pending_queue)) {
        send_json_message(client_socket, 400, 0, "No pending booking requests in the queue");
        return;
    }

    // Enforce FIFO: only the front booking in the queue can be processed next
    const Booking *front = peek(&g_pending_queue);
    if (front->booking_id != booking_id) {
        char msg[160];
        snprintf(msg, sizeof(msg),
                 "FIFO order enforced: Pending Booking #%d must be processed before Booking #%d",
                 front->booking_id, booking_id);
        send_json_message(client_socket, 409, 0, msg);
        return;
    }

    // If approving, ensure no existing Approved booking conflicts with this slot
    if (approve && has_booking_conflict(front->lab_id, front->booking_date,
                                        front->time_slot, booking_id, 1)) {
        send_json_message(client_socket, 409, 0,
                          "Cannot approve: Another approved booking already exists for this lab, date, and time slot");
        return;
    }

    const char *new_status = approve ? "Approved" : "Rejected";
    sqlite3 *db = db_get_connection();
    const char *sql = "UPDATE Bookings SET status = ? WHERE booking_id = ?;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        send_json_message(client_socket, 500, 0, "Database error updating booking status");
        return;
    }

    sqlite3_bind_text(stmt, 1, new_status, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt,  2, booking_id);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        send_json_message(client_socket, 500, 0, "Failed to update booking status in database");
        return;
    }

    // Remove the processed booking from the front of the FIFO Queue
    Booking processed;
    dequeue(&g_pending_queue, &processed);

    send_json_message(client_socket, 200, 1,
                      approve ? "Booking approved and removed from pending queue"
                              : "Booking rejected and removed from pending queue");
}

// Route dispatcher for /api/labs and /api/bookings...
int booking_handle_api(SOCKET client_socket, const char *method,
                       const char *path, const char *query,
                       const char *body) {
    (void)query;

    if (strcmp(path, "/api/labs") == 0) {
        if (strcmp(method, "GET") == 0) {
            handle_get_labs(client_socket);
            return 1;
        }
        send_json_message(client_socket, 405, 0, "Method not allowed");
        return 1;
    }

    if (strcmp(path, "/api/bookings") == 0) {
        if (strcmp(method, "GET") == 0) {
            handle_get_bookings(client_socket);
            return 1;
        }
        if (strcmp(method, "POST") == 0) {
            handle_create_booking(client_socket, body);
            return 1;
        }
        send_json_message(client_socket, 405, 0, "Method not allowed");
        return 1;
    }

    // Match POST /api/bookings/{id}/approve or POST /api/bookings/{id}/reject
    if (strncmp(path, "/api/bookings/", 14) == 0) {
        int booking_id = 0;
        char action[16] = {0};
        if (sscanf(path + 14, "%d/%15s", &booking_id, action) == 2 && booking_id > 0) {
            if (strcmp(method, "POST") != 0) {
                send_json_message(client_socket, 405, 0, "Use POST for booking actions");
                return 1;
            }
            if (strcmp(action, "approve") == 0) {
                handle_process_booking(client_socket, booking_id, 1);
                return 1;
            }
            if (strcmp(action, "reject") == 0) {
                handle_process_booking(client_socket, booking_id, 0);
                return 1;
            }
        }
    }

    return 0;
}
