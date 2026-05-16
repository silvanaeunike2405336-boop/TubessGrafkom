@echo off
REM Build script for TUGASAKHIR1 project

echo Building TUGASAKHIR1...

REM Create build directory
if not exist build mkdir build

REM Navigate to build directory
cd build

REM Configure and build with CMake
cmake -G "Visual Studio 17 2022" ..
cmake --build . --config Release

if %ERRORLEVEL% EQU 0 (
    echo.
    echo Build successful! Executable: bin\TUGASAKHIR1.exe
) else (
    echo.
    echo Build failed!
    exit /b 1
)

cd ..
