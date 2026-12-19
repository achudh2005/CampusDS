# CampusDS – Windows Setup Guide

## 1. Prerequisites

- **Operating System:** Windows 10 or Windows 11 (64-bit)
- **C Compiler:** GCC via **MinGW-w64** (or **Code::Blocks with MinGW**)
- **Libraries:**
  - **SQLite3** (`backend/vendor/sqlite3.c` and `sqlite3.h`) — already included in this project!
  - **cJSON** (`backend/vendor/cJSON.c` and `cJSON.h`) — already included in this project!
  - **Winsock2** (`ws2_32`) — built into Windows and MinGW-w64.

---

## 2. Installing GCC (MinGW-w64) on Windows

If you already have **Code::Blocks with MinGW** installed (`C:\Program Files\CodeBlocks\MinGW\bin\gcc.exe`), `start.bat` automatically detects it—no extra setup is required!

Otherwise, install MinGW-w64 using one of these methods:

### Option A: Using WinGet (Recommended)
Open **PowerShell** or **Command Prompt** and run:
```bat
winget install BrechtSanders.WinLibs.POSIX.UCRT
```
Then restart your terminal and verify:
```bat
gcc --version
```

### Option B: Using Code::Blocks with MinGW
1. Download the `codeblocks-XX.XXmingw-setup.exe` installer from the official Code::Blocks website.
2. Install it to the default path `C:\Program Files\CodeBlocks`.
3. `start.bat` will automatically detect `C:\Program Files\CodeBlocks\MinGW\bin\gcc.exe`.

### Adding GCC to Windows PATH (Optional if not using default paths)
1. Press `Win + S` and search for **Edit the system environment variables**.
2. Click **Environment Variables...**.
3. Under **System variables** (or **User variables**), select **Path** and click **Edit**.
4. Add the `bin` folder path (e.g., `C:\mingw64\bin` or `C:\Program Files\CodeBlocks\MinGW\bin`).
5. Click **OK** to save and open a new Command Prompt.

---

## 3. Running CampusDS

1. Navigate to the `CampusDS` project folder.
2. Double-click **`start.bat`**.
3. On the very first run, `start.bat` compiles `sqlite3.c` into `build/sqlite3.o` (this takes ~20–30 seconds once) and then links `campusds.exe`. Subsequent runs skip recompiling `sqlite3.c` and start in ~2 seconds!
4. Your default browser will open automatically at **`http://localhost:8080`**.

---

## 4. Stopping CampusDS

Double-click **`stop.bat`**.
This cleanly notifies the C server to close the port `8080` socket, save and close `database/campus.db`, free all memory, and delete `campusds.pid`.

---

## 5. Running Unit Tests Manually

To compile and execute the 4 standalone Data Structure unit tests:
```bat
mingw32-make test
```
Or compile one test directly with GCC, for example:
```bat
gcc -Wall -Wextra -Iconfig -Ibackend tests/test_priorityqueue.c backend/service/priorityqueue.c -o build/test_priorityqueue.exe
build\test_priorityqueue.exe
```
