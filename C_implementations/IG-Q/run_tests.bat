@echo off
rem === Run the PLC test suite ===
rem Requires: project to be built first (run build_all.bat or run_everything.bat)

echo === Running PLC Examples Tests ===

if not exist build\Release\plc_test_runner.exe (
    echo [ERROR] Executable not found. Please run build_all.bat first.
    exit /b 1
)

build\Release\plc_test_runner.exe
if %ERRORLEVEL% EQU 0 (
    echo.
    echo [SUCCESS] All tests passed!
) else (
    echo.
    echo [FAIL] Some tests failed.
)

