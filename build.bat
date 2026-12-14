@echo off
setlocal enabledelayedexpansion

echo =====================================================================
echo  Building Aurelia University Smart Visual Library (C++17 Backend)
echo =====================================================================

set SRCS=backend\src\main.cpp backend\src\RackLinkedList.cpp backend\src\BookBST.cpp backend\src\IssueQueue.cpp backend\src\OperationStack.cpp backend\src\LibrarySorter.cpp backend\src\LibraryManager.cpp backend\src\HttpServer.cpp

REM Check standard common MinGW / WinLibs / MSYS2 / WinGet paths if not already in PATH
where g++ >nul 2>nul
if %errorlevel% neq 0 (
    if exist "%USERPROFILE%\.local\w64devkit\bin\g++.exe" set "PATH=%USERPROFILE%\.local\w64devkit\bin;%PATH%"
    if exist "%LOCALAPPDATA%\Microsoft\WinGet\Links\g++.exe" set "PATH=%LOCALAPPDATA%\Microsoft\WinGet\Links;%PATH%"
    if exist "C:\msys64\ucrt64\bin\g++.exe" set "PATH=C:\msys64\ucrt64\bin;%PATH%"
    if exist "C:\msys64\mingw64\bin\g++.exe" set "PATH=C:\msys64\mingw64\bin;%PATH%"
    if exist "C:\mingw64\bin\g++.exe" set "PATH=C:\mingw64\bin;%PATH%"
    for /d %%D in ("%LOCALAPPDATA%\Microsoft\WinGet\Packages\BrechtSanders.WinLibs*") do (
        if exist "%%D\mingw64\bin\g++.exe" set "PATH=%%D\mingw64\bin;%PATH%"
    )
)

where g++ >nul 2>nul
if %errorlevel%==0 (
    echo [Compiler] Found g++
    g++ -std=c++17 -O2 -Wall -Wextra -static -Ibackend\include %SRCS% -o library_server.exe -lws2_32
    goto :check_build
)

where clang++ >nul 2>nul
if %errorlevel%==0 (
    echo [Compiler] Found clang++
    clang++ -std=c++17 -O2 -Wall -Wextra -Ibackend\include %SRCS% -o library_server.exe -lws2_32
    goto :check_build
)

where cl >nul 2>nul
if %errorlevel%==0 (
    echo [Compiler] Found MSVC cl
    cl /std:c++17 /O2 /EHsc /Ibackend\include %SRCS% /Fe:library_server.exe ws2_32.lib
    goto :check_build
)

echo.
echo [ERROR] No C++ compiler ^(g++, clang++, or cl^) was found.
echo Please install MinGW-w64 ^(WinLibs^) by running in PowerShell:
echo   winget install BrechtSanders.WinLibs.POSIX.UCRT
exit /b 1

:check_build
if %errorlevel% neq 0 (
    echo [ERROR] Compilation failed.
    exit /b 1
)
echo [SUCCESS] Built library_server.exe
exit /b 0
