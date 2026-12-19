#include "service.h"
#include "priorityqueue.h"
#include "../student/student.h"
#include "../common/database.h"
#include "../common/utils.h"
#include "../vendor/cJSON.h"
#include "../../config/config.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Binary Max Heap storing all currently Pending service requests
static PriorityQueue g_service_pq;

// Map numeric priority (1, 2, 3) to human-readable label.
static const char *priority_label(int priority) {
    if (priority == PRIORITY_HIGH) return "High";
    if (priority == PRIORITY_MEDIUM) return "Medium";
    return "Low";
}

// Convert a ServiceRequest struct into a cJSON object.
static cJSON *service_to_json(const ServiceRequest *req) {
    cJSON *obj = cJSON_CreateObject();
    if (obj == NULL) {
        return NULL;
    }
    cJSON_AddNumberToObject(obj, "request_id", req->request_id);
    cJSON_AddStringToObject(obj, "student_id", req->student_id);
    cJSON_AddStringToObject(obj, "category", req->category);
    cJSON_AddStringToObject(obj, "description", req->description);
    cJSON_AddNumberToObject(obj, "priority", req->priority);
    cJSON_AddStringToObject(obj, "priority_label", priority_label(req->priority));
    cJSON_AddStringToObject(obj, "status", req->status);
    cJSON_AddStringToObject(obj, "created_at", req->created_at);
    return obj;
}

// Helper to extract trimmed non-empty string from JSON.
static int get_json_str_field(const cJSON *root, const char *key, char *dest, size_t dest_size) {
    cJSON *item = cJSON_GetObjectItemCaseSensitive(root, key);
    if (!cJSON_IsString(item) || item->valuestring == NULL) {
        return 0;
    }
    safe_strncpy(dest, item->valuestring, dest_size);
    trim_whitespace(dest);
    return is_non_empty(dest);
}

// Validate allowed service categories.
static int is_valid_category(const char *category) {
    return (strcmp(category, "Electrical") == 0 ||
            strcmp(category, "Computer") == 0 ||
            strcmp(category, "Furniture") == 0 ||
            strcmp(category, "Plumbing") == 0 ||
            strcmp(category, "Other") == 0);
}

// Load all Pending service requests from SQLite into the Binary Max Heap on startup.
int service_module_init(void) {
    if (pq_init(&g_service_pq) != 0) {
        return -1;
    }

    sqlite3 *db = db_get_connection();
    if (db == NULL) {
        return -1;
    }

    const char *sql =
        "SELECT request_id, student_id, category, description, priority, status, created_at "
        "FROM ServiceRequests WHERE status = 'Pending' "
        "ORDER BY request_id ASC;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        fprintf(stderr, "[Service Error] Failed to load pending service requests: %s\n", sqlite3_errmsg(db));
        return -1;
    }

    int loaded = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW) {
        ServiceRequest req;
        memset(&req, 0, sizeof(req));
        req.request_id = sqlite3_column_int(stmt, 0);
        safe_strncpy(req.student_id,  (const char *)sqlite3_column_text(stmt, 1), sizeof(req.student_id));
        safe_strncpy(req.category,    (const char *)sqlite3_column_text(stmt, 2), sizeof(req.category));
        safe_strncpy(req.description, (const char *)sqlite3_column_text(stmt, 3), sizeof(req.description));
        req.priority = sqlite3_column_int(stmt, 4);
        safe_strncpy(req.status,      (const char *)sqlite3_column_text(stmt, 5), sizeof(req.status));
        safe_strncpy(req.created_at,  (const char *)sqlite3_column_text(stmt, 6), sizeof(req.created_at));

        if (pq_insert(&g_service_pq, &req) == 0) {
            loaded++;
        }
    }

    sqlite3_finalize(stmt);
    printf("[Service] Loaded %d pending service request(s) into Binary Max Heap.\n", loaded);
    return 0;
}

// Free memory allocated for the Binary Max Heap.
void service_module_cleanup(void) {
    pq_free(&g_service_pq);
}

// GET /api/services -> Return all service requests + the highest-priority pending request (heap root).
static void handle_get_services(SOCKET client_socket) {
    sqlite3 *db = db_get_connection();
    const char *sql =
        "SELECT request_id, student_id, category, description, priority, status, created_at "
        "FROM ServiceRequests "
        "ORDER BY CASE status WHEN 'Pending' THEN 1 WHEN 'In Progress' THEN 2 ELSE 3 END, "
        "         priority DESC, created_at ASC, request_id ASC;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        send_json_message(client_socket, 500, 0, "Failed to query service requests");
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
        ServiceRequest req;
        memset(&req, 0, sizeof(req));
        req.request_id = sqlite3_column_int(stmt, 0);
        safe_strncpy(req.student_id,  (const char *)sqlite3_column_text(stmt, 1), sizeof(req.student_id));
        safe_strncpy(req.category,    (const char *)sqlite3_column_text(stmt, 2), sizeof(req.category));
        safe_strncpy(req.description, (const char *)sqlite3_column_text(stmt, 3), sizeof(req.description));
        req.priority = sqlite3_column_int(stmt, 4);
        safe_strncpy(req.status,      (const char *)sqlite3_column_text(stmt, 5), sizeof(req.status));
        safe_strncpy(req.created_at,  (const char *)sqlite3_column_text(stmt, 6), sizeof(req.created_at));

        cJSON *item = service_to_json(&req);
        if (item != NULL) {
            cJSON_AddItemToArray(arr, item);
        }
    }
    sqlite3_finalize(stmt);

    cJSON_AddBoolToObject(root, "success", 1);
    cJSON_AddNumberToObject(root, "pending_count", g_service_pq.size);

    // Expose the root of the Max Heap so the UI shows which request will be processed next
    const ServiceRequest *top = pq_peek(&g_service_pq);
    if (top != NULL) {
        cJSON *top_obj = service_to_json(top);
        if (top_obj != NULL) {
            cJSON_AddItemToObject(root, "next_request", top_obj);
        }
    } else {
        cJSON_AddNullToObject(root, "next_request");
    }

    cJSON_AddItemToObject(root, "requests", arr);
    send_json_object(client_socket, 200, root);
    cJSON_Delete(root);
}

// POST /api/services -> Submit a new service request to SQLite and insert into Max Heap.
static void handle_create_service(SOCKET client_socket, const char *body) {
    cJSON *json = cJSON_Parse(body);
    if (json == NULL) {
        send_json_message(client_socket, 400, 0, "Invalid JSON request body");
        return;
    }

    ServiceRequest req;
    memset(&req, 0, sizeof(req));

    if (!get_json_str_field(json, "student_id",  req.student_id,  sizeof(req.student_id)) ||
        !get_json_str_field(json, "category",    req.category,    sizeof(req.category)) ||
        !get_json_str_field(json, "description", req.description, sizeof(req.description))) {
        cJSON_Delete(json);
        send_json_message(client_socket, 400, 0, "Student ID, category, and description are required");
        return;
    }

    cJSON *prio_item = cJSON_GetObjectItemCaseSensitive(json, "priority");
    if (cJSON_IsNumber(prio_item)) {
        req.priority = prio_item->valueint;
    } else if (cJSON_IsString(prio_item) && prio_item->valuestring != NULL) {
        if (strcmp(prio_item->valuestring, "High") == 0) req.priority = PRIORITY_HIGH;
        else if (strcmp(prio_item->valuestring, "Medium") == 0) req.priority = PRIORITY_MEDIUM;
        else if (strcmp(prio_item->valuestring, "Low") == 0) req.priority = PRIORITY_LOW;
    }
    cJSON_Delete(json);

    // 1. Validate student exists using Hash Table lookup
    if (!student_exists(req.student_id)) {
        send_json_message(client_socket, 404, 0, "Student ID not found. Register the student first.");
        return;
    }

    // 2. Validate category and priority
    if (!is_valid_category(req.category)) {
        send_json_message(client_socket, 400, 0, "Invalid service category");
        return;
    }
    if (req.priority < PRIORITY_LOW || req.priority > PRIORITY_HIGH) {
        send_json_message(client_socket, 400, 0, "Priority must be High (3), Medium (2), or Low (1)");
        return;
    }

    // 3. Insert into SQLite
    sqlite3 *db = db_get_connection();
    const char *sql =
        "INSERT INTO ServiceRequests (student_id, category, description, priority, status) "
        "VALUES (?, ?, ?, ?, 'Pending');";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        send_json_message(client_socket, 500, 0, "Database error preparing service request insert");
        return;
    }

    sqlite3_bind_text(stmt, 1, req.student_id,  -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, req.category,    -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, req.description, -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt,  4, req.priority);

    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        send_json_message(client_socket, 500, 0, "Failed to save service request to database");
        return;
    }

    req.request_id = (int)sqlite3_last_insert_rowid(db);
    safe_strncpy(req.status, "Pending", sizeof(req.status));

    // Fetch exact created_at timestamp from SQLite so heap ordering matches DB timestamp
    const char *ts_sql = "SELECT created_at FROM ServiceRequests WHERE request_id = ?;";
    if (sqlite3_prepare_v2(db, ts_sql, -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_int(stmt, 1, req.request_id);
        if (sqlite3_step(stmt) == SQLITE_ROW && sqlite3_column_text(stmt, 0) != NULL) {
            safe_strncpy(req.created_at, (const char *)sqlite3_column_text(stmt, 0), sizeof(req.created_at));
        }
        sqlite3_finalize(stmt);
    }

    // 4. Insert into Binary Max Heap
    if (pq_insert(&g_service_pq, &req) != 0) {
        send_json_message(client_socket, 500, 0, "Saved to DB, but failed to insert into Priority Queue");
        return;
    }

    send_json_message(client_socket, 201, 1, "Service request submitted and added to Priority Queue");
}

// POST /api/services/process -> Extract the highest-priority request from Max Heap and mark In Progress.
static void handle_process_highest_priority(SOCKET client_socket) {
    if (pq_is_empty(&g_service_pq)) {
        send_json_message(client_socket, 400, 0, "No pending service requests in the Priority Queue");
        return;
    }

    ServiceRequest top_req;
    if (pq_extract_max(&g_service_pq, &top_req) != 0) {
        send_json_message(client_socket, 500, 0, "Failed to extract request from Priority Queue");
        return;
    }

    sqlite3 *db = db_get_connection();
    const char *sql = "UPDATE ServiceRequests SET status = 'In Progress' WHERE request_id = ?;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        // Re-insert into heap if DB failed so state remains consistent
        pq_insert(&g_service_pq, &top_req);
        send_json_message(client_socket, 500, 0, "Database error processing service request");
        return;
    }

    sqlite3_bind_int(stmt, 1, top_req.request_id);
    int rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        pq_insert(&g_service_pq, &top_req);
        send_json_message(client_socket, 500, 0, "Failed to update service request status");
        return;
    }

    safe_strncpy(top_req.status, "In Progress", sizeof(top_req.status));

    cJSON *root = cJSON_CreateObject();
    cJSON *req_obj = service_to_json(&top_req);
    if (root == NULL || req_obj == NULL) {
        cJSON_Delete(root);
        cJSON_Delete(req_obj);
        send_json_message(client_socket, 200, 1, "Highest-priority request processed");
        return;
    }

    char msg[160];
    snprintf(msg, sizeof(msg), "Processing Request #%d (%s priority - %s)",
             top_req.request_id, priority_label(top_req.priority), top_req.category);

    cJSON_AddBoolToObject(root, "success", 1);
    cJSON_AddStringToObject(root, "message", msg);
    cJSON_AddItemToObject(root, "request", req_obj);

    send_json_object(client_socket, 200, root);
    cJSON_Delete(root);
}

// POST /api/services/{id}/complete -> Mark a service request as Completed in SQLite and sync heap.
static void handle_complete_service(SOCKET client_socket, int request_id) {
    sqlite3 *db = db_get_connection();
    const char *check_sql = "SELECT status FROM ServiceRequests WHERE request_id = ?;";

    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(db, check_sql, -1, &stmt, NULL) != SQLITE_OK) {
        send_json_message(client_socket, 500, 0, "Database error checking service request");
        return;
    }

    sqlite3_bind_int(stmt, 1, request_id);
    int rc = sqlite3_step(stmt);
    if (rc != SQLITE_ROW) {
        sqlite3_finalize(stmt);
        send_json_message(client_socket, 404, 0, "Service request not found");
        return;
    }

    const char *current_status = (const char *)sqlite3_column_text(stmt, 0);
    if (current_status != NULL && strcmp(current_status, "Completed") == 0) {
        sqlite3_finalize(stmt);
        send_json_message(client_socket, 409, 0, "Service request is already completed");
        return;
    }
    sqlite3_finalize(stmt);

    const char *update_sql = "UPDATE ServiceRequests SET status = 'Completed' WHERE request_id = ?;";
    if (sqlite3_prepare_v2(db, update_sql, -1, &stmt, NULL) != SQLITE_OK) {
        send_json_message(client_socket, 500, 0, "Database error completing service request");
        return;
    }

    sqlite3_bind_int(stmt, 1, request_id);
    rc = sqlite3_step(stmt);
    sqlite3_finalize(stmt);

    if (rc != SQLITE_DONE) {
        send_json_message(client_socket, 500, 0, "Failed to mark service request as completed");
        return;
    }

    // If the request was still in the pending heap, remove it to keep heap and DB synchronized
    pq_remove_by_id(&g_service_pq, request_id);

    send_json_message(client_socket, 200, 1, "Service request marked as Completed");
}

// Route dispatcher for /api/services...
int service_handle_api(SOCKET client_socket, const char *method,
                       const char *path, const char *query,
                       const char *body) {
    (void)query;

    if (strcmp(path, "/api/services") == 0) {
        if (strcmp(method, "GET") == 0) {
            handle_get_services(client_socket);
            return 1;
        }
        if (strcmp(method, "POST") == 0) {
            handle_create_service(client_socket, body);
            return 1;
        }
        send_json_message(client_socket, 405, 0, "Method not allowed");
        return 1;
    }

    if (strcmp(path, "/api/services/process") == 0) {
        if (strcmp(method, "POST") == 0) {
            handle_process_highest_priority(client_socket);
            return 1;
        }
        send_json_message(client_socket, 405, 0, "Use POST to process next request");
        return 1;
    }

    if (strncmp(path, "/api/services/", 14) == 0) {
        int request_id = 0;
        char action[16] = {0};
        if (sscanf(path + 14, "%d/%15s", &request_id, action) == 2 &&
            request_id > 0 && strcmp(action, "complete") == 0) {
            if (strcmp(method, "POST") == 0) {
                handle_complete_service(client_socket, request_id);
            } else {
                send_json_message(client_socket, 405, 0, "Use POST to complete a request");
            }
            return 1;
        }
    }

    return 0;
}
