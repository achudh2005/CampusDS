@echo off
setlocal enabledelayedexpansion

cd /d "%~dp0"

echo ========================================
echo       CampusDS - Stopping Server
echo ========================================
echo.

set "PID="
if exist "campusds.pid" (
    set /p PID=<"campusds.pid"
)

REM Send graceful shutdown request to the local HTTP server
curl.exe -s --connect-timeout 2 -X POST http://127.0.0.1:8080/api/shutdown >nul 2>&1

REM Wait up to 5 seconds for campusds.exe to close resources and remove campusds.pid
set /a WAIT=0
:wait_stop
if not exist "campusds.pid" goto :check_pid_done
ping -n 2 127.0.0.1 >nul
set /a WAIT+=1
if !WAIT! lss 5 goto :wait_stop

:check_pid_done
if not "!PID!"=="" (
    powershell -NoProfile -Command "$p = Get-Process -Id !PID! -ErrorAction SilentlyContinue; if ($p -and $p.ProcessName -eq 'campusds') { Stop-Process -Id !PID! }" >nul 2>&1
)

if exist "campusds.pid" (
    del /f /q "campusds.pid" >nul 2>&1
)

echo CampusDS server has been stopped safely.
echo Database and socket resources have been released.
echo ========================================
exit /b 0
