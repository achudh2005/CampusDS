#include "database.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Global database handle kept private to database.c
static sqlite3 *g_db = NULL;

// Execute a single SQL statement that does not return rows (e.g. CREATE TABLE, PRAGMA).
static int db_exec_sql(const char *sql) {
    char *err_msg = NULL;
    int rc = sqlite3_exec(g_db, sql, NULL, NULL, &err_msg);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "[DB Error] %s\n", err_msg ? err_msg : sqlite3_errmsg(g_db));
        if (err_msg) {
            sqlite3_free(err_msg);
        }
        return -1;
    }
    return 0;
}

// Seed default laboratories only when the Laboratories table is empty.
static int db_seed_laboratories(void) {
    const char *count_sql = "SELECT COUNT(*) FROM Laboratories;";
    sqlite3_stmt *stmt = NULL;
    int rc = sqlite3_prepare_v2(g_db, count_sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "[DB Error] Failed to count Laboratories: %s\n", sqlite3_errmsg(g_db));
        return -1;
    }

    int count = 0;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        count = sqlite3_column_int(stmt, 0);
    }
    sqlite3_finalize(stmt);

    // If labs already exist, preserve existing data and skip seeding.
    if (count > 0) {
        return 0;
    }

    const char *labs[][3] = {
        {"Computer Lab 1",  "Block A - Room 101", "40"},
        {"Computer Lab 2",  "Block A - Room 102", "40"},
        {"Electronics Lab", "Block B - Room 201", "30"},
        {"Project Lab",     "Block C - Room 305", "25"}
    };

    const char *insert_sql = "INSERT INTO Laboratories (lab_name, location, capacity) VALUES (?, ?, ?);";
    rc = sqlite3_prepare_v2(g_db, insert_sql, -1, &stmt, NULL);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "[DB Error] Failed to prepare lab seed insert: %s\n", sqlite3_errmsg(g_db));
        return -1;
    }

    for (int i = 0; i < 4; i++) {
        sqlite3_reset(stmt);
        sqlite3_clear_bindings(stmt);
        sqlite3_bind_text(stmt, 1, labs[i][0], -1, SQLITE_STATIC);
        sqlite3_bind_text(stmt, 2, labs[i][1], -1, SQLITE_STATIC);
        sqlite3_bind_int(stmt, 3, atoi(labs[i][2]));

        if (sqlite3_step(stmt) != SQLITE_DONE) {
            fprintf(stderr, "[DB Error] Failed to seed lab %s: %s\n", labs[i][0], sqlite3_errmsg(g_db));
            sqlite3_finalize(stmt);
            return -1;
        }
    }

    sqlite3_finalize(stmt);
    printf("[DB] Seeded 4 default laboratories.\n");
    return 0;
}

// Open the SQLite database, enable foreign keys, create schema tables, and seed labs.
int db_init(const char *db_path) {
    if (g_db != NULL) {
        return 0;
    }

    int rc = sqlite3_open(db_path, &g_db);
    if (rc != SQLITE_OK) {
        fprintf(stderr, "[DB Error] Cannot open database '%s': %s\n",
                db_path, g_db ? sqlite3_errmsg(g_db) : "Unknown error");
        if (g_db) {
            sqlite3_close(g_db);
            g_db = NULL;
        }
        return -1;
    }

    // Wait up to 5 seconds if database is briefly locked.
    sqlite3_busy_timeout(g_db, 5000);

    // Enable SQLite foreign key constraint enforcement.
    if (db_exec_sql("PRAGMA foreign_keys = ON;") != 0) {
        db_close();
        return -1;
    }

    // 1. Students table
    const char *create_students_sql =
        "CREATE TABLE IF NOT EXISTS Students ("
        "    student_id TEXT PRIMARY KEY,"
        "    name TEXT NOT NULL,"
        "    department TEXT NOT NULL,"
        "    semester INTEGER NOT NULL,"
        "    email TEXT NOT NULL,"
        "    phone TEXT NOT NULL"
        ");";

    // 2. Laboratories table
    const char *create_labs_sql =
        "CREATE TABLE IF NOT EXISTS Laboratories ("
        "    lab_id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    lab_name TEXT NOT NULL,"
        "    location TEXT,"
        "    capacity INTEGER"
        ");";

    // 3. Bookings table
    const char *create_bookings_sql =
        "CREATE TABLE IF NOT EXISTS Bookings ("
        "    booking_id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    student_id TEXT NOT NULL,"
        "    lab_id INTEGER NOT NULL,"
        "    booking_date TEXT NOT NULL,"
        "    time_slot TEXT NOT NULL,"
        "    status TEXT DEFAULT 'Pending',"
        "    created_at TEXT DEFAULT CURRENT_TIMESTAMP,"
        "    FOREIGN KEY(student_id) REFERENCES Students(student_id),"
        "    FOREIGN KEY(lab_id) REFERENCES Laboratories(lab_id)"
        ");";

    // 4. ServiceRequests table
    const char *create_services_sql =
        "CREATE TABLE IF NOT EXISTS ServiceRequests ("
        "    request_id INTEGER PRIMARY KEY AUTOINCREMENT,"
        "    student_id TEXT NOT NULL,"
        "    category TEXT NOT NULL,"
        "    description TEXT NOT NULL,"
        "    priority INTEGER NOT NULL,"
        "    status TEXT DEFAULT 'Pending',"
        "    created_at TEXT DEFAULT CURRENT_TIMESTAMP,"
        "    FOREIGN KEY(student_id) REFERENCES Students(student_id)"
        ");";

    if (db_exec_sql(create_students_sql) != 0 ||
        db_exec_sql(create_labs_sql) != 0 ||
        db_exec_sql(create_bookings_sql) != 0 ||
        db_exec_sql(create_services_sql) != 0) {
        db_close();
        return -1;
    }

    // Create useful indexes and a partial unique index to prevent active booking conflicts.
    const char *create_indexes_sql =
        "CREATE INDEX IF NOT EXISTS idx_bookings_status ON Bookings(status);"
        "CREATE INDEX IF NOT EXISTS idx_services_status_prio ON ServiceRequests(status, priority, created_at);"
        "CREATE UNIQUE INDEX IF NOT EXISTS idx_bookings_unique_active "
        "ON Bookings(lab_id, booking_date, time_slot) "
        "WHERE status IN ('Pending', 'Approved');";

    if (db_exec_sql(create_indexes_sql) != 0) {
        db_close();
        return -1;
    }

    // Seed initial laboratory records if needed.
    if (db_seed_laboratories() != 0) {
        db_close();
        return -1;
    }

    return 0;
}

// Return the active SQLite connection handle.
sqlite3 *db_get_connection(void) {
    return g_db;
}

// Close the SQLite database connection safely.
void db_close(void) {
    if (g_db != NULL) {
        sqlite3_close(g_db);
        g_db = NULL;
    }
}

// Helper to execute a SELECT COUNT(*) query and store the result in *out_count.
static int query_count(const char *sql, int *out_count) {
    sqlite3_stmt *stmt = NULL;
    if (sqlite3_prepare_v2(g_db, sql, -1, &stmt, NULL) != SQLITE_OK) {
        return -1;
    }
    int rc = sqlite3_step(stmt);
    if (rc == SQLITE_ROW) {
        *out_count = sqlite3_column_int(stmt, 0);
        sqlite3_finalize(stmt);
        return 0;
    }
    sqlite3_finalize(stmt);
    return -1;
}

// Retrieve live counts for the dashboard from SQLite.
int db_get_dashboard_stats(int *total_students, int *total_labs,
                           int *total_bookings, int *pending_bookings,
                           int *pending_services) {
    if (g_db == NULL) {
        return -1;
    }
    if (query_count("SELECT COUNT(*) FROM Students;", total_students) != 0) return -1;
    if (query_count("SELECT COUNT(*) FROM Laboratories;", total_labs) != 0) return -1;
    if (query_count("SELECT COUNT(*) FROM Bookings;", total_bookings) != 0) return -1;
    if (query_count("SELECT COUNT(*) FROM Bookings WHERE status = 'Pending';", pending_bookings) != 0) return -1;
    if (query_count("SELECT COUNT(*) FROM ServiceRequests WHERE status = 'Pending';", pending_services) != 0) return -1;
    return 0;
}
