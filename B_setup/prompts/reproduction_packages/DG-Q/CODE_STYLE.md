# PLC Examples Code Style Guide

This document defines the coding standards and architectural patterns used in the 25 PLC-to-C translation examples. The goal is to ensure consistency, determinism, and a clear mapping between PLC concepts and C implementation.

## 1. Architectural Pattern: Cyclic Execution
All examples are designed for a **fixed-interval cyclic scan**.
- **Non-Blocking**: No `sleep()`, `delay()`, or while-loops that wait for external events.
- **Reentrancy**: Functions take a pointer to a state structure, allowing multiple instances of the same logic to run independently.
- **Determinism**: Every call to the `_cyclic` function executes in constant or near-constant time.

The project implements two patterns for sequential logic:
- **Step Chain (Classic)**: Explicit FSM with `switch-case` state management.
- **Coroutine (Linear)**: Linear control flow using the `sp_coroutine` library to simulate sequential execution across multiple cycles.

## 2. Data Structure Organization
Every case uses a single "Instance Structure" to encapsulate all data. This mirrors a PLC Data Block (DB).

### Structure Hierarchy
```c
typedef struct {
    struct {
        // Read-only inputs from hardware/sensors
    } In;

    struct {
        // Write-only outputs to actuators/indicators
    } Out;

    struct {
        // Tunable setpoints, constants, or configuration
    } Param;

    struct {
        // Persistent internal state (timers, counters, FSM states)
    } S;
} CaseName_t;
```

## 3. Naming Conventions
| Entity | Convention | Example |
|---|---|---|
| **Type Names** | PascalCase with `_t` suffix | `TrafficLight_t` |
| **Functions** | `caseXX_name_cyclic` | `case04_traffic_light_cyclic` |
| **Input Variables** | PascalCase | `In.PedBtn` |
| **Output Variables** | PascalCase | `Out.LightRed` |
| **Parameters** | PascalCase | `Param.TGreen` |
| **Internal State** | PascalCase | `S.State` |
| **FSM States** | `S_` prefix, ALL_CAPS | `S_GREEN`, `S_IDLE` |
| **Constants** | ALL_CAPS | `EPSILON`, `POS_PICK` |

## 4. Logic Implementation Patterns

### 4.1 Sequential Logic (Step Chain)
For processes with a defined sequence, a `switch-case` state machine is used:
1.  **State Transition**: Check transition conditions $\rightarrow$ update `S.State` $\rightarrow$ reset timer.
2.  **Action**: Set `Out` variables based on the current state.

### 4.2 Sequential Logic (Coroutine)
For processes that benefit from linear readability, a coroutine is used:

1.  **Linear Flow**: Logic is written as a sequential block inside a `while(true)` loop.
2.  **Condition Gating**: `cr_wait_until(cr, condition)` pauses execution until the condition is met.
3.  **Timed Phases**: `cr_wait_ms(cr, duration)` pauses execution for a specific time.
4.  **Safety Checks**: A dedicated `bool scan_x(cr_t *cr)` callback holds the
    safety interlocks (E-Stop, overload) and is passed to `cr_setup`. It is
    invoked by the scheduler before every task slice; returning `false` holds
    safe outputs and discards the interrupted task sequence. The scheduler
    continues observing scans and restarts the task when the interlock clears.
    Safety checks must NOT be duplicated inside the task body.
5.  **Execution**: `_init` calls `cr_setup(&inst->cr, task, scan, inst)`;
    `_cyclic` calls `cr_start(&inst->cr)`. The test calls
    `cr_run_scheduler(&inst->cr, caseXX_name_cyclic)` exactly once.
    The scheduler in `common/cr.c` owns the scan loop
    (scan → task → `on_scan` test hook); the test installs `inst.cr.on_scan`
    and never calls `_cyclic` directly.

### 4.3 Safety Interlocks
Safety logic is implemented as a **High-Priority Override**. It is placed at the very top of the `_cyclic` function and can return early or overwrite outputs regardless of the current FSM state.

### 4.4 Timing
Time is handled using absolute timestamps to avoid drift:
- `get_current_time()` returns current system time in ms.
- `plc_timer_expired(start_time, duration)` checks if the specified duration has passed.

## 5. Type Mapping
| PLC Type | C Type | Justification |
|---|---|---|
| BOOL | `plc_bool_t` (`bool`) | Standard boolean logic |
| INT / DINT | `plc_int_t` (`int32_t`) | Fixed-width signed 32-bit integer |
| REAL | `plc_real_t` (`float`) | IEEE 754 single precision |
| TIME | `plc_time_t` (`uint32_t`) | Milliseconds since boot |
