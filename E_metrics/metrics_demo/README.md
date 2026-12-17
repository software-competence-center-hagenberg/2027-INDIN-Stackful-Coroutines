# Metrics Demo — Case 00 (Blinker)

A minimal, self-contained example that demonstrates the metrics pipeline on a single PLC case (blinking LED). It was extracted from the IG-Q implementation so that the benchmark suite (cases 01–25) is not polluted by a trivially simple case.

## How it works

The same blinker behavior is implemented two ways:

- **Step-chain** (`case00_blinker.c`): a classic 4-state FSM (`S_ENABLE -> S_ON -> S_DISABLE -> S_OFF`) that checks a timer on every scan and updates the state explicitly.
- **Coroutine** (`case00_blinker_cr.c`): a linear `while (true)` loop that calls `cr_wait_ms()` to suspend between LED phases — the step-chain's state bookkeeping disappears into the coroutine runtime.

Both export the same API (`case00_blinker_init` / `case00_blinker_cyclic`) and are driven by `main.c`, which runs 200 scans (2 s) of mock time at a 10 ms scan rate and checks that the LED turns on and toggles off again.
Only one variant is linked at a time, selected by the CMake option `USE_COROUTINE`.

The metrics pipeline then measures the two implementation files (`case00_blinker.c` and `case00_blinker_cr.c`) — **not** `main.c` or the `common/` support files — with the same tools used for the 25 benchmark cases (see `../tool_versions.md`).

## What to run

Run the commands below from `E_metrics/metrics_demo`. From the repository root, first run `cd E_metrics/metrics_demo`. The build examples assume Windows and a Visual Studio CMake generator, which places Debug executables in `Debug/`.

### 1. Build and run both variants

```bat
:: Step-chain variant
cmake -S . -B build_step
cmake --build build_step
build_step\Debug\blinker_demo.exe

:: Coroutine variant
cmake -S . -B build_coro -DUSE_COROUTINE=ON
cmake --build build_coro
build_coro\Debug\blinker_demo.exe
```

Both print:

```
case00 blinker demo: 200 scans, LED on=1, toggled off after on=1
PASS
```

This confirms that both variants pass the demo's checks: the LED turns on and subsequently turns off during 200 scans. The demo does not compare their complete output traces or establish equivalence for all inputs.

### 2. Measure the files

```bat
:: Per-file metrics: scc (code lines, cyclomatic), lizard (cyclomatic),
:: custom counters (cognitive complexity, functions, FSM states)
python ..\scoring_algorithm\metrics.py case00_blinker.c case00_blinker_cr.c

:: Cognitive complexity via clang-tidy. First generate the compile
:: database (clang-tidy needs it to find the headers), then run one file
:: at a time. The .clang-tidy in this folder enables the cognitive
:: complexity check at threshold 0, so every function is reported.
python gen_compile_commands.py
clang-tidy --p=. case00_blinker.c
clang-tidy --p=. case00_blinker_cr.c
```

Sum the per-function scores **for functions defined in the file itself** (the pipeline ignores inlined functions reported from `cr.h`, such as `cr_wait_ms`). For the step-chain file that is `_init` (1) + `_cyclic` (10) = 11; for the coroutine file `_init` (1) + `blinker_coroutine` (1)
+ `_cyclic` (1) = 3.

## What the numbers say

The metric values for this runnable demo differ from those of the code snippet in the paper. The demo includes boilerplate needed to build and run it, plus additional branches such as initialization and null-pointer checks; the paper snippet presents a simplified excerpt.

Measured values for the two files:

| Metric | Step-chain | Coroutine | Delta |
|--------|-----------|-----------|-------|
| scc code lines | 45 | 26 | −19 (−42.2%) |
| scc cyclomatic complexity | 9 | 5 | −4 (−44.4%) |
| lizard cyclomatic complexity | 12 | 6 | −6 (−50.0%) |
| custom cognitive complexity | 54 | 10 | −44 (−81.5%) |
| custom function count | 2 | 2 | 0 |
| custom FSM state count | 4 | 0 | −4 (−100.0%) |
| clang-tidy cognitive complexity | 11 | 3 | −8 (−72.7%) |

Reading them:

- **scc code lines** — lines of actual code (no blanks/comments). The coroutine variant is 42% shorter: no state enum, no timer fields, no per-state branches.
- **scc / lizard cyclomatic complexity** — number of independent paths through the code (branches + 1). The step-chain's `switch` over 4 states plus timer checks creates more paths than the coroutine's single loop with two waits. The two tools differ slightly because they count constructs differently (lizard also counts function parameters and loop conditions).
- **custom cognitive complexity** — the paper's SonarQube-style score (`..\scoring_algorithm\custom_cognitive.py`): branch keywords weighted by nesting depth, plus `&&`/`||` and ternaries. This is where the gap is largest (−81.5%): the FSM's nested `switch`/`case`/`if` structure accumulates nesting penalties that the flat coroutine loop avoids.
- **custom function count** — A heuristic count of C function definitions.
  The step-chain source defines two functions (`_init`, `_cyclic`); the coroutine source defines those plus the static `blinker_coroutine` helper.
  The heuristic misses this helper's `static void` signature, so the reported count is two for both files despite three definitions in the coroutine file.
- **custom FSM state count** — `S_`-prefixed enum entries in the header.
  The coroutine variant has none: its "states" are implicit in the suspension points, which is exactly the point of the paper.
- **clang-tidy cognitive complexity** — LLVM's `readability-function-cognitive-complexity` (threshold 0, so every function is reported). Summed over the functions defined in the file itself (header inlines from `cr.h` are excluded, as in the pipeline): the step-chain's `_cyclic` scores 10 (plus 1 for `_init`), the coroutine's three functions score 1 each.

The takeaway: for the same behavior, the coroutine variant is smaller, has fewer paths, and — most notably — a much lower cognitive complexity, because explicit state management is replaced by suspension. The 25-case benchmark in Section C applies the same measurement to all cases; this demo shows the pipeline on the smallest possible case.

