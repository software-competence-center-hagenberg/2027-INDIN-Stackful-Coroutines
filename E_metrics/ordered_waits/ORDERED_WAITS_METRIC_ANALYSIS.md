# Ordered waits and measured changes

The input is `ordered_waits_by_implementation.csv`, which records the number of
normal-path sensor or timer phase waits actually expressed by each coroutine
implementation. It excludes the initial trigger, per-scan yields, fault recovery,
and steady-state monitoring. The metric source is `comparison_all.csv`. Cases
01–25 in each of `IG-Q`, `DG-Q`, and `DG-G`
are included; case 00 and the older `reproduction` are excluded.

Each case compares its coroutine with the step-chain implementation **in the same
reproduction**. The table shows arithmetic means of the paired deltas
(coroutine minus step chain), so negative numbers mean less code or a lower
complexity score. `clang cognitive` ignores macro expansions; the last column
counts them. The improvement count refers to clang cognitive with macros ignored.

| Reproduction | Waits | Cases | Mean code LOC Δ | Mean clang cognitive Δ, macros ignored | Improved cases | Mean clang cognitive Δ, macros counted |
|---|---:|---:|---:|---:|---:|---:|
| IG-Q | 0 | 12 | +5.42 | +0.58 | 5 | +4.42 |
| IG-Q | 1 | 2 | −7.00 | −6.50 | 2 | +15.50 |
| IG-Q | 2 | 5 | −16.80 | −9.40 | 5 | −0.20 |
| IG-Q | 3 | 4 | −12.50 | −8.75 | 4 | +5.25 |
| IG-Q | 4 | 2 | −36.00 | −12.50 | 2 | +10.50 |
| **IG-Q** | **2+** | **11** | **−18.73** | **−9.73** | **11** | **+3.73** |
| **IG-Q** | **All** | **25** | **−6.20** | **−4.52** | **18** | **+5.00** |
| DG-Q | 0 | 13 | +7.38 | +0.85 | 3 | +3.62 |
| DG-Q | 1 | 3 | −10.33 | −8.67 | 2 | +17.00 |
| DG-Q | 2 | 4 | −2.25 | −4.50 | 4 | +21.50 |
| DG-Q | 3 | 4 | −15.50 | −7.50 | 4 | +17.75 |
| DG-Q | 4 | 1 | −29.00 | −13.00 | 1 | +28.00 |
| **DG-Q** | **2+** | **9** | **−11.11** | **−6.78** | **9** | **+20.56** |
| **DG-Q** | **All** | **25** | **−1.40** | **−3.04** | **14** | **+11.32** |
| DG-G | 0 | 11 | +5.18 | +2.91 | 2 | +11.18 |
| DG-G | 1 | 2 | −9.00 | −1.00 | 1 | +19.00 |
| DG-G | 2 | 6 | −21.17 | −12.00 | 5 | +17.00 |
| DG-G | 3 | 4 | −22.50 | −9.75 | 4 | +10.25 |
| DG-G | 4 | 2 | −48.50 | −11.50 | 2 | +19.50 |
| **DG-G** | **2+** | **12** | **−26.17** | **−11.17** | **11** | **+15.17** |
| **DG-G** | **All** | **25** | **−11.00** | **−4.16** | **14** | **+13.72** |

The strongest descriptive pattern is in the macro-ignored clang measure: every
implementation with at least two ordered waits improves in the IG-Q and DG-Q
reproductions, and 11 of 12 improve in DG-G. The mean reduction is 6.78–11.17
points in these groups. Zero-wait implementations average a small increase in
the same score and an increase of about 5–7 lines of code. The code LOC trend
also favors implementations with multiple waits.

The macro-counted clang score tells a different story: it rises on average in
the 2+ group in all three reproductions. Wait macro expansion contributes
complexity to that measure, while the macro-ignored version also omits
predicates passed to wait macros. Neither should be read as a complete measure
of the source's readability or behavior.

These are descriptive groups, not a causal estimate of adding a wait. The same
case appears in three reproductions, cases vary in size and logic, and the
number of waits is partly an implementation choice. Some groups contain only
one or two cases. The CSV provides means for SCC and Lizard cyclomatic,
custom cognitive, both clang variants, and code LOC, plus counts and paired
percentage changes for every group.

From the appendix root, regenerate the summary CSV with
`pwsh -File E_metrics/measurement_scripts/analyze_ordered_waits.ps1` (or run the script in
Windows PowerShell).
