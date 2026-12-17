# Technical Analysis: Implementation Evolution of Coroutine Samples

## Executive Summary

This report analyzes the implementation differences between the `IG-Q` and `DG-Q` versions of three specific code samples (Case 1, 5, and 22). The analysis explains the shift in cognitive complexity metrics and identifies the technical drivers that influenced these changes.

The overarching finding is that the relative value of coroutines is highly dependent on **how the alternative (Step-Chain/FSM) is implemented** and **whether the coroutine is used to linearize a sequence or simulate a monitor**.

---

## Detailed Case Analysis

### Case 1: Conveyor Belt Control

**Metric Shift:** Significant Cognitive Win $\rightarrow$ Neutral / Slight Loss

| Version | Coroutine Implementation Strategy | Impact on Complexity |
| :--- | :--- | :--- |
| **IG-Q** | **High-Level Abstraction**: Used a dedicated helper function `wait_jam_timeout()`. The main coroutine read as a clean sequence of high-level events. | **Low**: Hidden complexity. |
| **DG-Q** | **Inlined Logic**: Moved timing and polling logic directly into the main coroutine via nested `while` loops and manual `sp_co_yield` calls. | **High**: Increased nesting and branching. |

**Key Technical Driver: Abstraction Loss**
In the IG-Q version, the "heavy lifting" of the timer was abstracted away. In DG-Q, the coroutine was written to be more "self-contained," but in doing so, it introduced nested loops and explicit safety checks (E-Stop/Stop) inside the running state. This transformed the code from a _declarative sequence_ into an _imperative loop_, erasing the cognitive advantage over the Step-Chain version.

---

### Case 5: Automated Gate Control

**Metric Shift:** Neutral / Slight Increase $\rightarrow$ Clear Cognitive Win

| Version | Step-Chain (SC) Implementation | Coroutine Implementation |
| :--- | :--- | :--- |
| **IG-Q** | Simple `switch` statement with basic state transitions. | Linear sequence (Wait $\rightarrow$ Open $\rightarrow$ Close). |
| **DG-Q** | **Formal FSM**: Implemented as a robust state machine with explicit states (`S_IDLE`, `S_OPENING`, `S_CLOSING`, `S_REVERSING`). | Remained a linear sequence, effectively "flattening" the FSM. |

**Key Technical Driver: Relative Complexity Gain**
The coroutine didn't necessarily get simpler, but the Step-Chain version became more "correct" and professional by adopting a formal FSM pattern. As the SC version grew in complexity to handle edge cases (like reversal and interlocking), the coroutine's ability to express the same logic as a linear top-to-bottom flow became significantly more valuable.

---

### Case 22: Fire Alarm System

**Metric Shift:** Slight Win $\rightarrow$ Significant Cognitive Loss

| Version | Control Flow Pattern | Resulting Structure |
| :--- | :--- | :--- |
| **IG-Q** | **Declarative**: Used `cr_wait_until()` to gate transitions (Wait for Fire $\rightarrow$ Alarm $\rightarrow$ Wait for Clear $\rightarrow$ Wait for Reset $\rightarrow$ Siren Off). | Linear and readable. |
| **DG-Q** | **Imperative Polling**: Used a `while(true)` loop that calculates fire status and enters a nested `while` loop to poll for a reset. | "Loop-in-Loop" structure. |

**Key Technical Driver: Pattern Mismatch**
A Fire Alarm is a _monitoring_ task (always-on, reactive), not a _sequential_ task. 
- The SC version is a simple "scan" (if $X$ then $Y$), which is the natural way to write monitors.
- DG-Q coroutine attempted to force this monitor into a sequence. Because it used nested loops to check for "Still Fire" and "Reset Pressed," it created a more complex structure than the simple procedural check it replaced.

---

## Synthesis & Conclusion

The differences across these three cases illustrate the **"Linearization Paradox"** in PLC programming:

1.  **When it works (Case 5):** Coroutines provide a massive win when they replace complex, multi-state FSMs that have a clear sequential "happy path."
2.  **When it fails (Case 22):** Coroutines can increase complexity when forced onto "flat" monitoring logic, as they introduce unnecessary loop nesting to simulate a continuous scan.
3.  **The Implementation Trap (Case 1):** The cognitive benefit of coroutines is fragile; inlining low-level polling logic (instead of using high-level primitives like `cr_wait_until`) can quickly turn a clean sequence back into a complex state machine.

**Final Verdict:** To maintain the cognitive advantage, coroutines must be implemented using **high-level synchronization primitives** and should be reserved for tasks that are **inherently sequential** rather than purely reactive.
