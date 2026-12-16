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
4.  **Execution**: The coroutine is driven by `CR_RUN(&instance->cr)` inside the `_cyclic` function.
5.  **Persistence**: The host runs initialization and all scans inside
    `cr_execute(body, arg, max_tasks)` (1–16 tasks). It calls the original
    `sp_co_start` once; `_cyclic` returns within that active session. Each
    instance has an independent task in the session pool. Normal scans resume;
    safety overrides call `cr_reset`. `cr_destroy` removes one instance's task;
    session completion destroys the pool, including any remaining tasks.
    Instance handles must not be used after the session returns. Each pool
    slot reserves 32 KiB on the scanning thread's stack, plus a driver slot.
    Nested sessions on the same thread are rejected. There is no fibers shim.
6.  **Phase visibility**: `cr_wait_next(cr, condition)` yields at least once
    before checking the next transition. Keep `S.State` synchronized for
    monitoring; the suspended program counter still drives the sequence.
7.  **Reactive control**: Limits, PID outputs and other continuous calculations
    run once per scan and end with a yield. They must keep checking new inputs
    while a sequential phase is waiting.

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
