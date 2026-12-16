# PLC Examples User Guide

This project contains 25 industrial PLC logic examples translated into a standardized, deterministic C format. The examples are designed for cyclic execution, mirroring how actual PLC runtimes operate.

## Project Structure
- `common/`: Shared type definitions and PLC utilities (timers, PID).
- `examples/`: The 25 case implementations (each with a `.h` and `.c` file).
- `tests/`: Test harnesses and the central test runner.
- `build/`: Build output directory (binaries and intermediate files).
- `CMakeLists.txt`: Root CMake configuration.
- `examples/CMakeLists.txt`: Subdirectory CMake configuration (example library).
- `build_all.bat`: Build script (uses CMake under the hood, outputs to `build/`).
- `run_tests.bat`: Test execution script.
- `run_everything.bat`: Build + test in one step (uses CMake).
- `CMakePresets.json`: CMake presets for generator-agnostic builds.

## Architectural Pattern
Each example implements a `_cyclic` function. These functions are:
- **Non-blocking**: No delays or sleep calls.
- **Deterministic**: Constant time execution per scan.
- **State-based**: Using the **Step Chain** (FSM) methodology.
- **Encapsulated**: All state is stored in an instance structure passed by pointer.

## Building and Running

The project uses CMake (3.15+) with automatic source discovery. No manual file listing required — adding a new `.c` file is picked up automatically.

### Prerequisites

- **CMake 3.15+** installed and on your `PATH`.
- **MSVC**: Visual Studio 2022 Community (or higher) with the "Desktop development with C++" workload.
- **GCC**: MinGW-w64 or MSYS2 with `gcc` on your `PATH`.

### CMake Targets

| Target              | Type       | Description                                    |
| ------------------- | ---------- | ---------------------------------------------- |
| `plc_utils`         | Library    | Shared utilities from `common/` (timers, PID). |
| `plc_examples`      | Library    | All 25 PLC example implementations.            |
| `plc_test_runner`   | Executable | Test runner that links all tests + examples.   |

### CMake Presets (Preferred — Requires CMake 3.23+)

A `CMakePresets.json` file is included so you don't need to remember generator names or architecture flags:

```powershell
cmake --preset default       # Configure (MSVC x64)
cmake --build --preset default   # Build (Release)
.\build\Release\plc_test_runner.exe  # Run tests (Visual Studio generator; build\plc_test_runner.exe with MinGW)
```

### Batch Scripts (Windows Convenience)

The batch scripts use CMake under the hood. They require CMake 3.15+ and a C compiler on your `PATH`.

```cmd
run_everything.bat    # Configure + build + run tests in one step
build_all.bat         # Configure + build only
run_tests.bat         # Run tests only
```

### Full CMake Commands (Fallback)

**MSVC:**

```powershell
cmake -B build -S . -G "Visual Studio 17 2022" -A x64 -- && cmake --build build --config Release -- && .\build\Release\plc_test_runner.exe
```

**GCC/MinGW-w64:**

```bash
cmake -B build -S . -G "MinGW Makefiles" -- && cmake --build build -- && ./build/plc_test_runner.exe
```

## Testing Methodology
Each example is verified using a dedicated test harness in the `/tests` folder. The tests:
1. Instantiate the PLC data structure.
2. Mock the system time to simulate precisely timed events.
3. Feed specific input vectors (e.g., pressing a button, triggering a sensor).
4. Execute the `_cyclic` function.
5. Assert that the outputs and internal states match the engineering specifications.

## Mapping to Requirements
The files are named `case01` through `case25`, providing a 1-to-1 mapping to the specifications in `Case_Requirements.md`.