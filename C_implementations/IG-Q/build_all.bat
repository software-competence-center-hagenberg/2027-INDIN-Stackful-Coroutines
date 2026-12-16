@echo off
rem === Build all PLC examples and the test runner using CMake ===
rem Requires: CMake 3.15+ and a C compiler (MSVC or MinGW-w64)
rem
rem This script replaces the legacy cl.exe approach. CMake handles
rem source discovery automatically ? no manual file listing needed.

echo === Building PLC Examples with CMake ===

cmake -B build -S . -A x64
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configure failed.
    exit /b %ERRORLEVEL%
)

cmake --build build --config Release
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake build failed.
    exit /b %ERRORLEVEL%
)

echo.
echo [SUCCESS] Build complete: build\Release\plc_test_runner.exe

