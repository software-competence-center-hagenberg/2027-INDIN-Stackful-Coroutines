# Metrics

This directory contains the measurement tools, retained datasets, and figures for the paired step-chain and coroutine implementations of 25 benchmark cases in IG-Q, DG-Q, and DG-G. Statistical analyses are in [F_statistics](../F_statistics/README.md).

## Start with the demo

The runnable [Blinking LED metrics demo](metrics_demo/README.md) walks through building both implementation styles and measuring a single case. Its README includes commands and expected results. This is case 00, which is excluded from the 25-case benchmark. Its metric values differ from the paper's simplified snippet because the runnable version includes boilerplate and additional branches.

## Contents

| Location | Purpose |
|---|---|
| [scoring_algorithm/](scoring_algorithm/) | Per-file metrics, custom cognitive-complexity heuristic, and clang-tidy integration |
| [measurement_scripts/](measurement_scripts/) | Measurement, comparison, refresh, and regression-check scripts |
| [raw_metrics/](raw_metrics/) | Retained per-implementation CSVs and the merged `comparison_all.csv` |
| [ordered_waits/](ordered_waits/) | Manually recorded normal-path ordered-wait counts, summaries, and [analysis](ordered_waits/ORDERED_WAITS_METRIC_ANALYSIS.md) |
| [figure_scripts/](figure_scripts/) | Figure generators |
| [figures/](figures/README.md) | Generated additional figures, descriptions, and regeneration commands |
| [analysis/](analysis/) | Case notes and implementation-comparison reports |
| [metrics_demo/](metrics_demo/README.md) | Standalone Blinking LED example |
| [tool_versions.md](tool_versions.md) | Tool requirements and complete dataset refresh instructions |

## Reproduce the results

Run commands from the repository root unless a linked guide says otherwise.

1. Follow the [verification instructions](../D_verification/README.md) to build the benchmark implementations and check their tested behavior.
2. Follow the [dataset refresh instructions](tool_versions.md#reproduce-the-complete-metrics-dataset) to rerun measurements. The refresh writes fresh metrics, wait summaries, figures, logs, and provenance to a new output bundle, preserving retained results.
   It reuses the recorded ordered-wait counts rather than deriving them from source.
3. To regenerate only the figures from retained data, use the [figure commands](figures/README.md#regeneration). The [compact heatmap](figures/comparison_heatmap_compact.pdf) is the version used in the paper; an expanded version adds case names and separate relative and absolute panels.
4. Follow the [statistical reproduction instructions](../F_statistics/README.md#reproduction) to analyze the retained dataset. The metrics refresh does not rerun statistics.

## Reading the data

`raw_metrics/comparison_all.csv` contains one paired row per case and implementation: 75 rows covering the same 25 cases in three implementations.
Each pair compares coroutine and step-chain code within one implementation.
The 75 rows are not 75 independent benchmark cases.

Metrics include code LOC, SCC and Lizard cyclomatic complexity, the custom cognitive-complexity heuristic, and clang-tidy cognitive complexity. Both macro-counted and macro-ignored clang-tidy scores are retained; the latter are the primary setting. Ignoring macros also omits complexity inside wait-macro arguments. See the [figures README](figures/README.md) for the setting used by each plot.

Differences generally mean coroutine minus step-chain, so negative values favor coroutines. The ordered-waits improvement figure explicitly uses the opposite sign. Ordered-wait counts describe implemented normal-path sensor/timer phase waits, excluding initial triggers, per-scan yields, fault recovery, and steady-state monitoring.
