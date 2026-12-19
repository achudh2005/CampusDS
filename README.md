# CampusDS – Smart Campus Management System Using Data Structures in C

## 1. Project Introduction

**CampusDS** is a complete, lightweight web application developed with a **C backend** (Winsock HTTP server + SQLite database) and a **vanilla HTML/CSS/JavaScript frontend**. It demonstrates how core **Data Structures and Algorithms (DSA)** work inside a practical campus management system.

You can launch the entire system on Windows by double-clicking a single file: **`start.bat`**, and shut it down safely using **`stop.bat`**.

---

## 2. Project Objectives

- Demonstrate real-world use of **Singly Linked Lists**, **Hash Tables**, **Queues (FIFO)**, and **Priority Queues (Binary Max Heap)** in C.
- Synchronize in-memory data structures with persistent **SQLite** database storage.
- Build a standalone **C HTTP server** using Windows **Winsock2** without relying on Apache, XAMPP, Node.js, or Python.
- Provide a clean, beginner-friendly, responsive web dashboard for managing campus operations.

---

## 3. Technologies Used

| Layer | Technology | Purpose |
| :--- | :--- | :--- |
| **Frontend** | HTML5, CSS3, Vanilla JavaScript (`fetch`) | Responsive multi-page dashboard and forms |
| **Backend** | C Language + Windows Winsock2 (`-lws2_32`) | Local HTTP server (`127.0.0.1:8080`) and business logic |
| **JSON Parsing** | `cJSON` (`backend/vendor/cJSON.c`, `cJSON.h`) | Parsing request payloads and formatting JSON responses |
| **Database** | SQLite3 C Amalgamation (`backend/vendor/sqlite3.c`, `sqlite3.h`) | Embedded relational database (`database/campus.db`) |
| **Compiler** | GCC (MinGW-w64 for Windows) | Compiling backend C code into `campusds.exe` |

---

## 4. Project Folder Structure

```text
CampusDS/
├── start.bat                  # One-click compiler, DB initializer, server & browser launcher
├── stop.bat                   # Safe server shutdown script
├── Makefile                   # Optional build & test automation for mingw32-make
├── README.md                  # Main project documentation
├── config/
│   └── config.h               # Port, DB path, hash table & heap constants
├── database/
│   └── campus.db              # Persistent SQLite database (auto-created on startup)
├── frontend/
│   ├── index.html             # Landing page (Dashboard)
│   ├── dashboard.html         # Live CampusDS dashboard
│   ├── students.html          # Module 1 UI: Student Management
│   ├── booking.html           # Module 2 UI: Lab & Facility Booking
│   ├── service_requests.html  # Module 3 UI: Service Request Management
│   ├── css/style.css          # Responsive dashboard styling
│   └── js/
│       ├── main.js            # Shared fetch helpers & dashboard loader
│       ├── students.js        # Student page logic
│       ├── booking.js         # Booking page logic
│       └── services.js        # Service request page logic
├── backend/
│   ├── main.c                 # Entry point, DB init, module init/cleanup, PID handling
│   ├── vendor/                # Bundled SQLite3 amalgamation & cJSON library
│   ├── server/                # Winsock HTTP/1.1 server & static file handler
│   ├── common/                # SQLite setup, prepared-statement helpers, validation
│   ├── student/               # Module 1: student.c + linkedlist.c + hashtable.c
│   ├── booking/               # Module 2: booking.c + queue.c
│   └── service/               # Module 3: service.c + priorityqueue.c
├── docs/
│   ├── project_overview.md    # Architecture and API flow
│   ├── setup_guide.md         # Windows GCC & dependency installation guide
│   └── dsa_explanation.md     # Detailed DSA theory, code mapping & time complexities
└── tests/
    ├── test_linkedlist.c      # Unit tests for Student Linked List
    ├── test_hashtable.c       # Unit tests for Student Hash Table
    ├── test_queue.c           # Unit tests for Booking FIFO Queue
    └── test_priorityqueue.c   # Unit tests for Service Request Max Heap
```

---

## 5. Modules Description

1. **Student Management** (`frontend/students.html`, `backend/student/`)
   - Register, view, search, update, and delete student records.
   - Uses a **Singly Linked List** to store and traverse students and a **Hash Table (Separate Chaining)** for fast Student ID search.
2. **Lab and Facility Booking** (`frontend/booking.html`, `backend/booking/`)
   - View campus laboratories, submit booking requests, prevent schedule conflicts, and approve/reject pending bookings in strict **FIFO (First In, First Out)** order using a **Linked-List Queue**.
3. **Service Request Management** (`frontend/service_requests.html`, `backend/service/`)
   - Submit maintenance/technical service requests with priority levels (**High = 3**, **Medium = 2**, **Low = 1**).
   - Uses a **Binary Max Heap** so the highest-priority (and oldest on ties) request is processed first.

---

## 6. Data Structures Used

| Module | Data Structure | Purpose |
| :--- | :--- | :--- |
| Student Management | Singly Linked List | Stores loaded students and traverses them for table display |
| Student Management | Hash Table (Separate Chaining) | Fast lookup by `student_id` and duplicate detection |
| Lab Booking | Queue (`front` & `rear` pointers) | Maintains pending bookings in FIFO arrival order |
| Service Requests | Binary Max Heap | Processes highest-priority pending request first |

See [docs/dsa_explanation.md](docs/dsa_explanation.md) for step-by-step explanations and time complexities.

---

## 7. Database Design (SQLite)

The SQLite database `database/campus.db` contains 4 tables with foreign-key enforcement (`PRAGMA foreign_keys = ON`):
- `Students (student_id, name, department, semester, email, phone)`
- `Laboratories (lab_id, lab_name, location, capacity)` — seeded automatically with 4 sample labs on first run
- `Bookings (booking_id, student_id, lab_id, booking_date, time_slot, status, created_at)` — includes partial unique index preventing active conflicting bookings
- `ServiceRequests (request_id, student_id, category, description, priority, status, created_at)`

Data persists across server restarts; pending bookings and pending service requests are automatically reloaded into the Queue and Max Heap on startup.

---

## 8. Required Software Installation

- **Windows 10 or Windows 11**
- **GCC (MinGW-w64)** — either standalone MinGW-w64 or Code::Blocks with MinGW (`C:\Program Files\CodeBlocks\MinGW\bin`)
- **SQLite3 & cJSON** — already bundled as source files inside `backend/vendor/` so no separate `.dll` or library installation is required!

See [docs/setup_guide.md](docs/setup_guide.md) for detailed installation steps.

---

## 9. How to Compile the Backend

Automatic compilation happens when you run `start.bat`.
If you want to compile manually with GCC or `mingw32-make`:

```bat
mingw32-make
```

Or run unit tests:

```bat
mingw32-make test
```

---

## 10. How to Run the Project

1. Open the `CampusDS` folder in File Explorer.
2. Double-click **`start.bat`**.
3. Wait a few seconds while `start.bat`:
   - Checks GCC and dependencies
   - Compiles the C backend into `campusds.exe`
   - Initializes `database/campus.db`
   - Starts the C HTTP server at `http://127.0.0.1:8080`
   - Opens **`http://localhost:8080`** in your default web browser
4. Keep the **CampusDS Server** window open (minimized in your taskbar) while using the application.

---

## 11. How to Stop the Project

Double-click **`stop.bat`**.
This sends a safe local shutdown request (`POST /api/shutdown`) so the C server closes sockets, frees all in-memory data structures, closes SQLite properly, and deletes `campusds.pid`.

---

## 12. How Frontend and Backend Communicate

1. The browser loads HTML/CSS/JS files served directly by `backend/server/server.c`.
2. JavaScript calls `fetch()` to send JSON requests to `/api/...` endpoints on `http://localhost:8080`.
3. `server.c` parses HTTP headers, `Content-Length`, and JSON bodies using `cJSON`, then routes requests to `student.c`, `booking.c`, or `service.c`.
4. The backend updates both **SQLite** (disk persistence) and **DSA structures** (in-memory), then returns JSON with standard HTTP status codes (`200`, `201`, `400`, `404`, `409`, `500`).

---

## 13. Common Errors and Solutions

| Problem | Cause | Solution |
| :--- | :--- | :--- |
| `GCC compiler not found!` | MinGW-w64 is not installed or not in `PATH` | Install MinGW-w64 or Code::Blocks MinGW and add its `bin` folder to `PATH` (see `docs/setup_guide.md`) |
| `Bind to 127.0.0.1:8080 failed` | Port 8080 is already used by another program or an old server | Double-click `stop.bat` or close the program using port 8080 |
| `Student ID not found` when booking/requesting | Trying to create a booking/service request for an unregistered student | Register the Student ID first in **Student Management** |
| `Conflict: This laboratory is already booked...` | Another `Pending` or `Approved` booking exists for the same lab, date, and slot | Choose a different time slot, date, or laboratory |
| `FIFO order enforced...` | Clicking Approve/Reject on a newer pending booking before an older one | Process the booking shown in **Process Next Pending Booking (FIFO Queue Front)** first |
