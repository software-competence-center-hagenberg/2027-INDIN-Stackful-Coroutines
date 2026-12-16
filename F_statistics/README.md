# F_statistics

This folder contains the scripts and results for the statistical analysis of the paper.

## Reproduction

Run these commands from the appendix root (the parent of `F_statistics`).
Python 3.9+ is required. The Wilcoxon scripts require NumPy and SciPy; the
correlation scripts use only the Python standard library.

```powershell
python -m pip install numpy scipy
python F_statistics/scripts/wilcoxon_analysis_behavioral.py
python F_statistics/scripts/corr_states_vs_ordered_waits.py
python F_statistics/scripts/corr_by_group.py
```

All analysis scripts are in `scripts/` and print their reports to standard
output. To save a report, redirect it, for example:

```powershell
python F_statistics/scripts/wilcoxon_analysis_behavioral.py > F_statistics/results/wilcoxon_results_behavioral.txt
```

The behavioral analysis is used in the paper. The other three Wilcoxon scripts
provide alternative task groupings; run them with the same command pattern.
Reported p-values are unadjusted for multiple testing. The task-category and
wait-count analyses are exploratory; some groups contain fewer than five cases.

## Scripts

The four Wilcoxon scripts use six metrics and 25 paired cases per variant.
They report median differences with quartiles, the Wilcoxon statistic, and both
two-sided and one-sided (`Delta < 0`) p-values. Negative differences indicate
lower values for the coroutine implementation.

### `wilcoxon_analysis.py`
Performs Wilcoxon signed-rank tests for the coroutine vs step-chain comparison.

- Groups examples by task category (Sequence, Reactive, Mixed) based on the "Expected benefit" column.
- Tests whether the paired differences (Delta = m_coroutine - m_step) are systematically different from zero.
- Includes Kruskal-Wallis tests for RQ2 (distribution of Delta by task category and by number of ordered waits).

### `wilcoxon_analysis_mapping.py`
Similar to `wilcoxon_analysis.py`, but reads task categories from `../B_setup/benchmark_specifications/mapping.csv` instead of using hardcoded categories (path relative to this README).

- Reads the exact category labels from the mapping file.
- Provides the same Wilcoxon and Kruskal-Wallis analyses.
- **Note**: Some categories have very few cases, making the Kruskal-Wallis results less reliable.

### `wilcoxon_analysis_reactive_control.py`
Uses six task groups derived from `../B_setup/benchmark_specifications/mapping.csv`:

- interlock, path, pid, and queue retain their mapping labels.
- sequential becomes sequence.
- All remaining categories become "reactive control".
- Provides the same statistical tests as the other Wilcoxon scripts.
- **Note**: Several groups have small sample sizes, limiting the reliability of the Kruskal-Wallis tests.

### `wilcoxon_analysis_behavioral.py` ⭐ **Used in the paper**
Groups examples by **behavioral characteristics** rather than expected metric benefit:

- **sequence-dominated**: sequential and path tasks (including conveyor).
- **scan-based reactive**: threshold, pid, alternation, speed, and counter tasks.
- **mixed**: interlock and queue tasks that combine reactive decisions with ordered episodes.

This is an exploratory grouping that describes control behavior. The script provides Wilcoxon signed-rank tests and Kruskal-Wallis analyses for RQ2.

### `corr_states_vs_ordered_waits.py`
Computes correlations between:

- Number of states in the step (cyclic) variant (`step_custom_states` in `comparison_all.csv`).
- Number of implemented normal-path ordered waits in the coroutine variant (`ordered_waits_by_implementation.csv`, using the corresponding variant column).

Joins the files by case number and variant. Reports Pearson and Spearman
correlations per variant and pooled across all variants.

- **Result**: Pearson r is 0.776 (IG-Q), 0.824 (DG-Q), and 0.831 (DG-G); pooled r is 0.787. This describes a positive association, not a one-to-one correspondence between states and waits. Wait counts cover normal-path phases; state counts can include other control behavior.

### `corr_by_group.py`
Group-wise correlation analysis:

- **Part A**: Correlation between step states and coroutine ordered waits within each task category.
- **Part B**: Group differences in state count (per-group means and one-way ANOVA).
- Categories are read from the mapping file using each sample's numeric case prefix, preserving cases 01-25.
- **Result**: Within-category correlations vary: Pearson r is 0.689 for sequential, 0.231 for interlock, and -0.321 for path. The other six categories have constant columns, so their correlations are undefined. The pooled ANOVA reports F(8,66) = 25.80 with a nominal p-value of approximately 1.54e-17.

Pooled reports reuse each benchmark case across three variants. Treat pooled
correlations as descriptive and the ANOVA p-value as exploratory; the 75 rows
are not 75 independent benchmark cases.

## Results

The `results/` folder contains the output from running these scripts:

- `wilcoxon_results.txt` - output from `wilcoxon_analysis.py`
- `wilcoxon_results_mapping.txt` - output from `wilcoxon_analysis_mapping.py`
- `wilcoxon_results_reactive_control.txt` - output from `wilcoxon_analysis_reactive_control.py`
- `wilcoxon_results_behavioral.txt` - output from `wilcoxon_analysis_behavioral.py` (used in the paper)
- `corr_states_vs_ordered_waits.txt` - output from `corr_states_vs_ordered_waits.py`
- `corr_by_group.txt` - output from `corr_by_group.py`

## Data sources

Paths below are relative to this README. All scripts resolve input paths from
their own location, so input loading does not depend on the working directory.

All scripts read:

- `../E_metrics/raw_metrics/comparison_all.csv` - per-case step/coroutine metrics

The four Wilcoxon scripts and both correlation scripts also read:

- `../E_metrics/ordered_waits/ordered_waits_by_implementation.csv` - implemented normal-path waits, per case and variant

The mapping, reactive-control, and behavioral Wilcoxon scripts and `corr_by_group.py` also read:

- `../B_setup/benchmark_specifications/mapping.csv` - task category per sample

Cases 01-25 in IG-Q, DG-Q, DG-G.
