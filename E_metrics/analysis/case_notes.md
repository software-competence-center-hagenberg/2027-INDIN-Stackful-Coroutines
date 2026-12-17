# Notable findings

## Metric flips

The 2 projects divert on metrics in the following cases:

| Case | SCC Cyclo | Lizard Cyclo | Custom Cogn | clang-tidy Cogn | Flip Count | Cause |
|------|:---------:|:------------:|:-----------:|:--------------:|:----------:|-------|
| **22 Fire Alarm** | ✅ | ✅ | ✅ | ✅ | **4/4** | Declarative `cr_wait_until` → imperative `while(true)` polling with inlined zone-scan loops |
| **01 Conveyor** | — | ✅ | ✅ | ✅ | **3/4** | `wait_jam_timeout()` helper inlined as nested `while` loops (depth 2 → 4) |
| **08 Boiler Level** | — | — | ✅ | ✅ | **2/4** | Near-zero noise (Δ 2–7 pts); no structural change |
| **17 HSC Counter** | — | — | ✅ | ✅ | **2/4** | Near-zero noise (Δ 2–3 pts); no structural change |
| **02 Tank Level** | — | — | — | ✅ | **1/4** | clang-tidy only; small implementation difference |
| **04 Traffic Light** | — | — | — | ✅ | **1/4** | clang-tidy only; small implementation difference |
| **05 Auto Gate** | — | — | — | ✅ | **1/4** | SC upgraded to 4-state FSM (flat cases); CR gained 3-level nested `while` loops |
| **15 Escalator** | — | ✅ | — | — | **1/4** | Lizard only; 3-point change (−2 → +1), not meaningful |
| **16 Oil Separator** | — | — | ✅ | — | **1/4** | Custom cogn only; near-zero (−4 → +4) |

✅ = direction flip · — = no flip

### Flips by metric combination

| Combination | Cases |
|-------------|-------|
| All 4 metrics | 22 |
| 3 metrics (Lizard + Custom Cogn + clang-tidy) | 01 |
| 2 metrics (Custom Cogn + clang-tidy) | 08, 17 |
| 1 metric — clang-tidy only | 02, 04, 05 |
| 1 metric — Lizard only | 15 |
| 1 metric — Custom Cogn only | 16 |

### Root causes

#### Case 22 (Fire Alarm) — all 4 metrics

**Declarative → Imperative pattern change.** The IG-Q CR uses `cr_wait_until(any_confirmed_fire(fa))` as a high-level synchronization primitive — three clean suspension points in a flat sequence. DG-Q CR replaces this with a `while(true)` outer loop containing an inlined `for`-loop zone scan, then a nested `while(true)` inner loop with a second inlined `for`-loop to poll for fire-clear + reset. The `any_confirmed_fire()` helper is eliminated and its logic duplicated inline. Every metric that counts loops or nesting catches the added depth. This is a **pattern mismatch**: a monitoring task (always-on, reactive) forced into a sequential coroutine with manual polling.

#### Case 01 (Conveyor) — 3 of 4 metrics

**Helper function → Inlined nested loops.** The IG-Q CR extracts the jam-timeout logic into a `wait_jam_timeout()` helper with a single `while` loop, keeping the main coroutine at max nesting depth 2. DG-Q inlines the jam-watching directly into the coroutine as a nested `while (inst->In.JamSensor)` with an inner `if (plc_timer_expired)`, pushing max depth to 4. Safety checks (E-Stop/Stop) are also duplicated inside the coroutine's inner loop. SCC cyclomatic doesn't flip (-6 → 0) because inlining didn't add many new branch keywords — just nested existing ones deeper. All nesting-aware metrics catch the depth increase. This is the **implementation trap**: the cognitive benefit is fragile and depends on using high-level primitives.

#### Case 05 (Auto Gate) — clang-tidy only

**SC upgraded + CR nested (relative shift).** Two things happened simultaneously: (1) the SC version was upgraded from a 2-state switch to a formal 4-state FSM (`S_IDLE`/`S_OPENING`/`S_CLOSING`/`S_REVERSING`), but flat `case` labels keep clang-tidy scores low (18). (2) The CR version went from a flat `cr_wait_until` sequence to 3-level nested `while` loops (outer task → open/close `while` → reversal `while`), scoring 28. The custom cognitive metric still shows a CR win (-23 → -11) because its "every keyword gets nesting penalty" rule happens to favor the CR structure here — a **tool disagreement** on which version is simpler.

#### Cases 08 & 17 — 2 metrics (near-zero noise)

No structural change. Deltas are 2–7 points in both datasets. Both cases are simple (0 FSM states, few timers) and both implementations are essentially equivalent. Small differences in variable declarations or a single extra `if` tip the sign at the measurement boundary.

#### Cases 02, 04 — clang-tidy only (small implementation differences)

Minor structural differences in how the coroutine is written (e.g., an extra guard `if` or a slightly different loop shape) that clang-tidy's per-function scoring catches but the custom tool's file-level max does not. Not architecturally meaningful.

#### Case 15 (Escalator) — Lizard only

3-point change (−2 → +1). Not meaningful — within measurement noise.

#### Case 16 (Oil Separator) — Custom Cogn only

Near-zero flip (−4 → +4). The two implementations are structurally similar; the sign is determined by minor differences in how the custom tool's "every keyword in a nested block" rule applies to slightly different code shapes.

