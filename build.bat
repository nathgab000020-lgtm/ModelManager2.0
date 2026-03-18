@echo off
setlocal enabledelayedexpansion

:: Set vcpkg path (change this if your vcpkg is installed elsewhere)
set VCPKG_ROOT=C:\vcpkg
set VCPKG_TOOLCHAIN=%VCPKG_ROOT%\scripts\buildsystems\vcpkg.cmake

:: Set CMake path if not in PATH
set CMAKE_PATH_BIN=D:\PROGRAM FILES\CMake\bin
set CMAKE_PATH_ROOT=D:\PROGRAM FILES\CMake
if exist "%CMAKE_PATH_BIN%\cmake.exe" (
    set "PATH=%CMAKE_PATH_BIN%;%PATH%"
) else if exist "%CMAKE_PATH_ROOT%\cmake.exe" (
    set "PATH=%CMAKE_PATH_ROOT%;%PATH%"
)

echo [ModelManager2.0] Checking environment...

:: Check for CMake
cmake --version >nul 2>&1
if %errorlevel% neq 0 (
    echo [ERROR] CMake is not found in PATH. Please install CMake and restart your terminal.
    pause
    exit /b 1
)

:: Check for vcpkg
if not exist "%VCPKG_TOOLCHAIN%" (
    echo [ERROR] vcpkg toolchain not found at %VCPKG_TOOLCHAIN%
    echo Please ensure vcpkg is installed in C:\vcpkg or update the VCPKG_ROOT in this script.
    pause
    exit /b 1
)

echo [ModelManager2.0] 1. Installing dependencies via vcpkg...
"%VCPKG_ROOT%\vcpkg.exe" install --triplet x64-windows
if %errorlevel% neq 0 (
    echo [ERROR] vcpkg install failed.
    pause
    exit /b 1
)

echo [ModelManager2.0] 2. Configuring project with CMake...
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE="%VCPKG_TOOLCHAIN%" -DVCPKG_TARGET_TRIPLET=x64-windows
if %errorlevel% neq 0 (
    echo [ERROR] CMake configuration failed.
    pause
    exit /b 1
)

echo [ModelManager2.0] 3. Building project (Release)...
cmake --build build --config Release
if %errorlevel% neq 0 (
    echo [ERROR] Build failed.
    pause
    exit /b 1
)

echo.
echo [ModelManager2.0] Build Successful!
echo Executable is located at: build\Release\ModelManager2.0.exe
echo.
set /p run="Would you like to run the application now? (y/n): "
if /i "%run%"=="y" (
    echo [ModelManager2.0] Starting application...
    start "" "build\Release\ModelManager2.0.exe"
)

pause
