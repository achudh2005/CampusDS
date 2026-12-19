# CampusDS – Project Overview & Architecture

## 1. System Architecture

CampusDS uses a clean three-tier local architecture running entirely inside a single C executable (`campusds.exe`) and a local web browser:

```text
+-----------------------------------+
|      Web Browser (Frontend)       |
|  HTML + CSS + Vanilla JS (fetch)  |
+-----------------+-----------------+
                  | HTTP + JSON (127.0.0.1:8080)
                  v
+-----------------------------------+
|    C HTTP Server (server.c)       |
|  Winsock2 TCP Sockets + Router    |
+-----------------+-----------------+
                  |
     +------------+------------+
     |            |            |
     v            v            v
+---------+  +---------+  +---------+
| Student |  | Booking |  | Service |
| Module  |  | Module  |  | Module  |
| List +  |  |  Queue  |  |  Max    |
| HashTbl |  | (FIFO)  |  |  Heap   |
+----+----+  +----+----+  +----+----+
     |            |            |
     +------------+------------+
                  | SQLite C API (Prepared Statements)
                  v
+-----------------------------------+
|    SQLite Database (campus.db)    |
+-----------------------------------+
```

## 2. Startup & Persistence Lifecycle

1. **`campusds.exe` starts** and calls `db_init("database/campus.db")`:
   - Enables `PRAGMA foreign_keys = ON`.
   - Creates `Students`, `Laboratories`, `Bookings`, and `ServiceRequests` tables if missing.
   - Seeds 4 default laboratories if `Laboratories` is empty.
2. **Module Initialization**:
   - `student_module_init()` loads all students from SQLite into the **Singly Linked List** and **Hash Table**.
   - `booking_module_init()` loads all `'Pending'` bookings into the **FIFO Queue** ordered by `booking_id ASC`.
   - `service_module_init()` loads all `'Pending'` service requests into the **Binary Max Heap**.
3. **Runtime Synchronization**:
   - Every create, update, delete, approve, reject, process, or complete API call updates SQLite first using prepared statements and immediately synchronizes the in-memory data structures.
4. **Graceful Shutdown (`stop.bat` / `POST /api/shutdown`)**:
   - Exits the Winsock accept loop cleanly.
   - Frees all heap-allocated nodes/arrays in all four data structures.
   - Closes the SQLite database connection (`sqlite3_close`).
   - Deletes `campusds.pid`.

## 3. REST API Summary

### Dashboard
- `GET /api/dashboard` — Returns live counts (`total_students`, `total_labs`, `total_bookings`, `pending_bookings`, `pending_services`).

### Student Management
- `GET /api/students` — Traverses Linked List and returns all students.
- `GET /api/students/search?id=ST001` — Searches Hash Table by `student_id`.
- `POST /api/students` — Validates and registers a new student (`201 Created` or `409 Conflict` on duplicate).
- `PUT /api/students/{id}` — Updates student details in SQLite, Linked List, and Hash Table.
- `DELETE /api/students/{id}` — Deletes student from SQLite, Linked List, and Hash Table (`409` if referenced by bookings/services).

### Lab and Facility Booking
- `GET /api/labs` — Lists all laboratories from SQLite.
- `GET /api/bookings` — Lists all bookings plus `next_pending` from `peek()` on the FIFO Queue.
- `POST /api/bookings` — Validates student (via Hash Table), lab, date, conflict check; saves to SQLite and `enqueue()`s.
- `POST /api/bookings/{id}/approve` — Enforces FIFO (`peek()` must match `{id}`), checks approved conflict, approves in SQLite and `dequeue()`s.
- `POST /api/bookings/{id}/reject` — Enforces FIFO (`peek()` must match `{id}`), rejects in SQLite and `dequeue()`s.

### Service Request Management
- `GET /api/services` — Lists all service requests plus `next_request` from `pq_peek()` on the Max Heap.
- `POST /api/services` — Validates student (via Hash Table), category, priority; saves to SQLite and `pq_insert()`s.
- `POST /api/services/process` — Calls `pq_extract_max()` and updates the highest-priority request to `'In Progress'` in SQLite.
- `POST /api/services/{id}/complete` — Marks request `'Completed'` in SQLite and removes it from the Max Heap if still pending.
