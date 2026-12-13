@echo off
cd /d "%~dp0"

if not exist library_server.exe (
    call build.bat
    if %errorlevel% neq 0 exit /b 1
)

echo Starting C++17 Library Server on http://localhost:8080 ...
start "" http://localhost:8080
library_server.exe 8080 data frontend
if %errorlevel% neq 0 (
    echo.
    echo Server exited with an error.
    pause
)
