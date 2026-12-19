#include "../config/config.h"
#include "common/database.h"
#include "server/server.h"
#include "student/student.h"
#include "booking/booking.h"
#include "service/service.h"

#ifdef _WIN32
#include <windows.h>
#else
#include <signal.h>
#include <unistd.h>
#endif
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
// Handle Windows console Ctrl+C / Close events so resources are released safely.
static BOOL WINAPI console_ctrl_handler(DWORD ctrl_type) {
    if (ctrl_type == CTRL_C_EVENT ||
        ctrl_type == CTRL_CLOSE_EVENT ||
        ctrl_type == CTRL_BREAK_EVENT) {
        printf("\n[CampusDS] Shutdown signal received. Stopping server...\n");
        server_request_stop();
        return TRUE;
    }
    return FALSE;
}
#else
// Handle POSIX SIGINT / SIGTERM so resources are released safely on Linux.
static void posix_signal_handler(int sig) {
    (void)sig;
    printf("\n[CampusDS] Shutdown signal received. Stopping server...\n");
    server_request_stop();
}
#endif

// Write the current Process ID (PID) to campusds.pid.
static void write_pid_file(void) {
    FILE *fp = fopen(PID_FILE, "w");
    if (fp != NULL) {
#ifdef _WIN32
        fprintf(fp, "%lu\n", (unsigned long)GetCurrentProcessId());
#else
        fprintf(fp, "%lu\n", (unsigned long)getpid());
#endif
        fclose(fp);
    }
}

// Remove the PID file during clean shutdown.
static void remove_pid_file(void) {
    remove(PID_FILE);
}

int main(int argc, char *argv[]) {
    // 1. Initialize SQLite database (creates file, tables, indexes, and default labs)
    if (db_init(DB_PATH) != 0) {
        fprintf(stderr, "[CampusDS Error] Database initialization failed.\n");
        return 1;
    }

    // If launched with --init-db, exit immediately after initializing the database.
    if (argc > 1 && strcmp(argv[1], "--init-db") == 0) {
        db_close();
        return 0;
    }

    // 2. Load persisted records from SQLite into in-memory Data Structures
    if (student_module_init() != 0 ||
        booking_module_init() != 0 ||
        service_module_init() != 0) {
        fprintf(stderr, "[CampusDS Error] Failed to initialize application modules.\n");
        student_module_cleanup();
        booking_module_cleanup();
        service_module_cleanup();
        db_close();
        return 1;
    }

    // 3. Register module API handlers with the HTTP server
    server_set_handlers(student_handle_api, booking_handle_api, service_handle_api);

    // 4. Register console/signal handler and record PID
#ifdef _WIN32
    SetConsoleCtrlHandler(console_ctrl_handler, TRUE);
#else
    signal(SIGINT, posix_signal_handler);
    signal(SIGTERM, posix_signal_handler);
    signal(SIGPIPE, SIG_IGN);
#endif
    write_pid_file();

    // 5. Start the local HTTP server (blocks until shutdown is requested)
    int server_result = server_start(SERVER_HOST, SERVER_PORT);

    // 6. Free all in-memory data structures, close SQLite, and remove PID file
    student_module_cleanup();
    booking_module_cleanup();
    service_module_cleanup();
    db_close();
    remove_pid_file();

    return (server_result == 0) ? 0 : 1;
}
