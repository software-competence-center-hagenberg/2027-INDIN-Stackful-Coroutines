# Platform Configurations

CMake presets defining the build platforms used for the benchmark projects
(IG-Q, DG-Q, DG-G). The presets are consumed by the top-level benchmark build
file, which is provided in
`B_experimental_setup/build_configuration/CMakeLists.txt`.

## Presets

| Preset | Generator | Platform / Compiler | Build type | Binary dir |
|--------|-----------|---------------------|------------|------------|
| `default` | Visual Studio 17 2022 | MSVC, x64 | Release | `build/` |
| `mingw` | MinGW Makefiles | GCC (MinGW-w64) | Release | `build_mingw/` |

The `default` (MSVC x64 Release) preset is the configuration on which all
reported metrics and test results were measured. The `mingw` preset serves as
a cross-platform build check.

## Usage

```bat
:: MSVC x64 Release (the measured configuration)
cmake --preset default
cmake --build --preset default

:: MinGW-w64
cmake --preset mingw
cmake --build --preset mingw
```
