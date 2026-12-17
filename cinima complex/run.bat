@echo off
setlocal
if not exist cinema_server.exe (
    call build.bat
    if %ERRORLEVEL% neq 0 exit /b 1
)

echo Starting C Backend Server on http://localhost:8080 ...
start "" http://localhost:8080
cinema_server.exe 8080
