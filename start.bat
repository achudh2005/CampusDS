@echo off
setlocal enabledelayedexpansion

REM Always run from the directory containing start.bat
cd /d "%~dp0"

echo ========================================
echo        CampusDS - Campus Management
echo ========================================
echo.

REM 1. Check if CampusDS server is already running
curl.exe -s -f --connect-timeout 1 http://127.0.0.1:8080/api/dashboard >nul 2>&1
if !errorlevel! equ 0 (
    echo CampusDS server is already running on http://localhost:8080.
    echo Opening browser...
    if "%CAMPUSDS_NO_BROWSER%"=="" start "" "http://localhost:8080"
    goto :end_ok
)

if exist "campusds.pid" (
    set /p EXISTING_PID=<"campusds.pid"
    if not "!EXISTING_PID!"=="" (
        powershell -NoProfile -Command "if ((Get-Process -Id !EXISTING_PID! -ErrorAction SilentlyContinue).ProcessName -eq 'campusds') { exit 0 } else { exit 1 }" >nul 2>&1
        if !errorlevel! equ 0 (
            echo CampusDS server is already running ^(PID !EXISTING_PID!^).
            echo Opening browser at http://localhost:8080 ...
            if "%CAMPUSDS_NO_BROWSER%"=="" start "" "http://localhost:8080"
            goto :end_ok
        ) else (
            del /f /q "campusds.pid" >nul 2>&1
        )
    )
)

REM 2. Check whether GCC is installed
echo Checking GCC...
where gcc >nul 2>&1
if errorlevel 1 (
    if exist "C:\Program Files\CodeBlocks\MinGW\bin\gcc.exe" (
        set "PATH=C:\Program Files\CodeBlocks\MinGW\bin;%PATH%"
    ) else if exist "C:\mingw64\bin\gcc.exe" (
        set "PATH=C:\mingw64\bin;%PATH%"
    ) else if exist "C:\msys64\mingw64\bin\gcc.exe" (
        set "PATH=C:\msys64\mingw64\bin;%PATH%"
    ) else if exist "C:\MinGW\bin\gcc.exe" (
        set "PATH=C:\MinGW\bin;%PATH%"
    )
)

where gcc >nul 2>&1
if errorlevel 1 (
    echo.
    echo [ERROR] GCC compiler not found!
    echo Please install MinGW-w64 ^(or Code::Blocks with MinGW^) and add its bin folder to PATH.
    echo See docs\setup_guide.md for detailed instructions.
    goto :end_fail
)

REM 3. Check required dependencies (SQLite3, cJSON, Winsock)
echo Checking dependencies...
if not exist "backend\vendor\sqlite3.h" (
    echo [ERROR] Missing backend\vendor\sqlite3.h
    goto :end_fail
)
if not exist "backend\vendor\sqlite3.c" (
    echo [ERROR] Missing backend\vendor\sqlite3.c
    goto :end_fail
)
if not exist "backend\vendor\cJSON.h" (
    echo [ERROR] Missing backend\vendor\cJSON.h
    goto :end_fail
)
if not exist "backend\vendor\cJSON.c" (
    echo [ERROR] Missing backend\vendor\cJSON.c
    goto :end_fail
)
if not exist "database" mkdir "database"
if not exist "build" mkdir "build"

REM 4. Compile C backend
echo Compiling C backend...
if not exist "build\sqlite3.o" (
    echo   Compiling SQLite3 amalgamation ^(first run only^)...
    gcc -c -O2 backend\vendor\sqlite3.c -o build\sqlite3.o
    if errorlevel 1 (
        echo [ERROR] Failed to compile SQLite3!
        goto :end_fail
    )
)

set "SRC_FILES=backend\main.c backend\server\server.c backend\common\database.c backend\common\utils.c backend\vendor\cJSON.c"
if exist "backend\student\student.c" set "SRC_FILES=!SRC_FILES! backend\student\student.c backend\student\linkedlist.c backend\student\hashtable.c"
if exist "backend\booking\booking.c" set "SRC_FILES=!SRC_FILES! backend\booking\booking.c backend\booking\queue.c"
if exist "backend\service\service.c" set "SRC_FILES=!SRC_FILES! backend\service\service.c backend\service\priorityqueue.c"

gcc -Wall -Wextra -O2 -Iconfig -Ibackend !SRC_FILES! build\sqlite3.o -o campusds.exe -lws2_32
if errorlevel 1 (
    echo.
    echo [ERROR] Compilation failed! Please check the C compiler errors above.
    goto :end_fail
)

REM 5. Initialize SQLite database
echo Initializing database...
campusds.exe --init-db
if errorlevel 1 (
    echo [ERROR] Database initialization failed!
    goto :end_fail
)

REM 6. Start CampusDS HTTP server
echo Starting CampusDS server...
start "CampusDS Server" /MIN campusds.exe

REM 7. Wait until server is ready
set /a RETRIES=0
:wait_loop
curl.exe -s -f --connect-timeout 1 http://127.0.0.1:8080/api/dashboard >nul 2>&1
if !errorlevel! equ 0 goto :server_ready
set /a RETRIES+=1
if !RETRIES! geq 12 (
    echo.
    echo [ERROR] CampusDS server did not become ready on http://127.0.0.1:8080.
    echo Check if port 8080 is already in use by another application.
    goto :end_fail
)
ping -n 2 127.0.0.1 >nul
goto :wait_loop

:server_ready
echo.
echo Server running at:
echo http://localhost:8080
echo.
echo Opening browser...
if "%CAMPUSDS_NO_BROWSER%"=="" start "" "http://localhost:8080"
echo ========================================
echo Keep the CampusDS Server window open while using the app.
echo Double-click stop.bat to stop the server safely.

:end_ok
exit /b 0

:end_fail
echo.
echo ========================================
echo CampusDS startup failed.
echo ========================================
if "%CAMPUSDS_NO_PAUSE%"=="" pause
exit /b 1
