# Verification

This section contains functional test reports, recorded scan traces, the scripts
that compare step-chain and coroutine behavior, and shared trace instrumentation.
The controllers and their test scenarios are in [C_implementations](../C_implementations/).
The packaged runners contain functional tests only; runtime and memory-overhead
measurement code has been removed.

## Contents

| Location | Purpose |
|----------|---------|
| [scripts/](scripts/) | Build, collect, and compare traces for IG-Q, DG-Q, and DG-G. |
| [trace_support/](trace_support/) | `trace_case01.h` and `trace_cases.h`, shared by the three test suites. Keep this directory when building the implementations. |
| [trace_results/gate_results/](trace_results/gate_results/) | Saved build logs and step-chain/coroutine trace outputs for all three variants. |
| [trace_results/gate_results/comparison.txt](trace_results/gate_results/comparison.txt) | Recorded gate outcome: all 75 case pairs match. |
| [trace_results/TRACE_COLLECTION_AND_COMPARISON.md](trace_results/TRACE_COLLECTION_AND_COMPARISON.md) | Instrumentation, compared fields, alignment rules, and comparison limits. |
| [trace_results/TRACE_COMPARISON_REPORT.md](trace_results/TRACE_COMPARISON_REPORT.md) | Recorded findings associated with trace equivalence. |

Other Markdown files in `trace_results/` provide case notes, implementation
comparisons, and complexity analysis.

## Run functional tests

Run the following PowerShell commands from the **online_appendix directory**.
Use CMake and a C11 compiler. This example selects Visual Studio 2022 with its
x64 C/C++ toolchain installed; a working Ninja/compiler environment can also be
used with the appropriate CMake generator options.

```powershell
cmake -S C_implementations/DG-Q -B D_verification/build/DG-Q-step -G "Visual Studio 17 2022" -A x64 -DUSE_COROUTINE=OFF -DBUILD_CORO_TESTS=OFF
cmake --build D_verification/build/DG-Q-step --config Release
ctest --test-dir D_verification/build/DG-Q-step -C Release --output-on-failure

cmake -S C_implementations/DG-Q -B D_verification/build/DG-Q-coroutine -G "Visual Studio 17 2022" -A x64 -DUSE_COROUTINE=ON -DBUILD_CORO_TESTS=OFF
cmake --build D_verification/build/DG-Q-coroutine --config Release
ctest --test-dir D_verification/build/DG-Q-coroutine -C Release --output-on-failure
```

Replace `DG-Q` with `IG-Q` or `DG-G` in both source and build paths to check the
other implementations. Keep separate build directories for each variant and
implementation style. Stop if configuration, compilation, or testing fails.

Each shared functional suite covers 25 cases. CTest registration differs:
IG-Q registers individual cases, while DG-Q and DG-G register the full runner
as one functional test. CTest's test count therefore does not directly equal
the number of scenarios. A direct `plc_test_runner.exe` run prints the case
summary. IG-Q additionally provides a coroutine-specific suite, enabled with
`USE_COROUTINE=ON` and `BUILD_CORO_TESTS=ON`.

Passing these tests checks the scripted scenarios against their assertions.
The trace gate below separately checks agreement between implementation styles.

## Recompare the saved traces

Use **PowerShell 7 or later**. No compilation is required. From the appendix root:

```powershell
pwsh -File D_verification/scripts/compare_case01_traces.ps1 -TraceDir D_verification/trace_results/gate_results -FailOnDifference
pwsh -File D_verification/scripts/compare_all_traces.ps1 -TraceDir D_verification/trace_results/gate_results -FailOnDifference
```

The first command compares Case 01 for all three variants; the second compares
Cases 02–25. Each reports `MATCH` or `DIFFERENT`; `-FailOnDifference` makes a
mismatch fail the command. Specify `-TraceDir` explicitly when using the saved
traces. The comparators read the saved runner outputs, and the Cases 02–25
comparator also reads the packaged case headers to decode their field layouts.

## Collect fresh traces and run the gate

From the appendix root, with PowerShell 7, CMake, and a working Windows C toolchain:

```powershell
pwsh -File D_verification/scripts/check_trace_equivalence.ps1 -Generator "Visual Studio 17 2022"
```

The gate builds the three variants in both styles, sets `PLC_TRACE_CASES` and
`PLC_TRACE_CASE01` while running the existing tests, and captures their output.
It requires a `25/25 passed` functional summary from each of the six runners,
then performs 25 comparisons per variant: **75 case pairs** in total. A failed
build, test run, missing comparison, or trace mismatch fails the gate.

The default output directories, relative to the appendix root, are:

- `D_verification/_trace_trial/equivalence_build/`: six builds.
- `D_verification/_trace_trial/equivalence_results/`: configure/build logs,
  raw runner outputs, and the new `comparison.txt`.

Fresh outputs are separate from the retained `trace_results/gate_results/`
snapshot. The script accepts `-BuildRoot` and `-TraceDir` to change destinations,
plus `-Generator`, `-CCompiler`, `-MakeProgram`, and `-CFlags` for the toolchain.
It currently locates Windows `.exe` runners.

## What trace agreement means

Comparisons are between step-chain and coroutine implementations **within each
variant**, not between IG-Q, DG-Q, and DG-G. Cases 02–25 compare mock time and
named input/output fields, ignoring struct padding. Boolean and integer values
must match exactly; real values use
`abs(a-b) <= 1e-5 * max(1, abs(a), abs(b))`. Case 01 also compares `S.State`
and uses exact recorded values, excluding the scan index.

For DG-Q and DG-G, the comparators omit the coroutine's initial time-zero slice
and require equal remaining row counts. Tests align the initial PID observation
in Case 19. Internal states in Cases 02–25, parameters, unobserved values, runtime
cost, and executions outside the scenarios are not covered by this gate.
