#ifndef DATABASE_H
#define DATABASE_H

#include "../vendor/sqlite3.h"

/*
 * SQLite Database Management
 * Opens/closes the SQLite connection, creates tables and indexes,
 * enforces foreign keys, and seeds initial laboratory records.
 */

// Open the SQLite database file, enable foreign keys, create tables, and seed labs.
// Returns 0 on success, -1 on failure.
int db_init(const char *db_path);

// Return the active sqlite3 database connection pointer.
sqlite3 *db_get_connection(void);

// Close the SQLite database connection safely.
void db_close(void);

// Fetch dashboard summary counts directly from SQLite.
// Returns 0 on success, -1 on error.
int db_get_dashboard_stats(int *total_students, int *total_labs,
                           int *total_bookings, int *pending_bookings,
                           int *pending_services);

#endif // DATABASE_H
