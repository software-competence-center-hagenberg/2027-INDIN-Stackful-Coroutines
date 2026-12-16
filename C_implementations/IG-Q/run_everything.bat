@echo off
rem === Build and run all tests using CMake ===
rem Requires: CMake 3.15+ and a C compiler (MSVC or MinGW-w64)

echo === Building PLC Examples with CMake ===

rem Configure (auto-detects generator; pass -G to override)
cmake -B build -S . -A x64
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake configure failed.
    exit /b %ERRORLEVEL%
)

rem Build
cmake --build build --config Release
if %ERRORLEVEL% NEQ 0 (
    echo [ERROR] CMake build failed.
    exit /b %ERRORLEVEL%
)

echo.
echo === Running Tests ===
build\Release\plc_test_runner.exe
if %ERRORLEVEL% EQU 0 (
    echo.
    echo [SUCCESS] All tests passed!
) else (
    echo.
    echo [FAIL] Some tests failed.
)

