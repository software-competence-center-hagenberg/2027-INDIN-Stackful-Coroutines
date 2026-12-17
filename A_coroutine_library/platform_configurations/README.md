# Platform Configurations

Reference CMake presets for the benchmark projects (IG-Q, DG-Q, DG-G).
Each project in [`C_implementations/`](../../C_implementations/) contains its own `CMakePresets.json` and `CMakeLists.txt`. CMake loads the presets from the selected project directory and configures that project's build; the reference copy here is not a standalone build project.

## Presets

| Preset | Generator | Platform / Compiler | Build type | Binary dir |
|--------|-----------|---------------------|------------|------------|
| `default` | Visual Studio 17 2022 | MSVC, x64 | Release | `build/` |
| `mingw` | MinGW Makefiles | GCC (MinGW-w64) | Release | `build_mingw/` |

The `default` (MSVC x64 Release) preset is the configuration on which all reported metrics and test results were measured. The `mingw` preset serves as a cross-platform build check.

## Usage

Run from a benchmark project directory. For example, from the repository root:

```bat
cd C_implementations\IG-Q

:: MSVC x64 Release (the measured configuration)
cmake --preset default
cmake --build --preset default

:: MinGW-w64
cmake --preset mingw
cmake --build --preset mingw
```

Use `DG-Q` or `DG-G` instead of `IG-Q` to build another project. Binary directories in the table are relative to that project directory. See the [verification instructions](../../D_verification/README.md) for separate step-chain/coroutine builds and test commands.
