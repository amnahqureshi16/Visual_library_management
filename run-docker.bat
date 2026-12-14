@echo off
setlocal enabledelayedexpansion
cd /d "%~dp0"

echo =====================================================================
echo  Starting Aurelia University Visual Library via Docker (C++17)
echo =====================================================================

docker info >nul 2>nul
if %errorlevel% neq 0 (
    echo [INFO] Docker daemon is not running yet. Launching Docker Desktop...
    if exist "%LOCALAPPDATA%\Programs\DockerDesktop\Docker Desktop.exe" (
        start "" "%LOCALAPPDATA%\Programs\DockerDesktop\Docker Desktop.exe"
    ) else if exist "C:\Program Files\Docker\Docker\Docker Desktop.exe" (
        start "" "C:\Program Files\Docker\Docker\Docker Desktop.exe"
    )
    echo Waiting for Docker engine to become ready (up to 60s)...
    for /L %%i in (1,1,30) do (
        timeout /t 2 /nobreak >nul
        docker info >nul 2>nul
        if !errorlevel!==0 goto :docker_ready
    )
    echo [ERROR] Docker Desktop did not start in time. Please open Docker Desktop and re-run run-docker.bat.
    pause
    exit /b 1
)

:docker_ready
echo [Docker] Building and starting C++17 library_server container...
docker compose up -d --build
if %errorlevel% neq 0 (
    echo [ERROR] Docker build/run failed.
    pause
    exit /b 1
)

echo [SUCCESS] Opening http://localhost:8080 in your browser...
start "" http://localhost:8080
echo Library server is running in Docker container "aurelia-visual-library-cpp".
pause
