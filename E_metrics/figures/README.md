# Figures

The figures compare step-chain and coroutine implementations of 25 cases in IG-Q, DG-Q, and DG-G. Filenames below omit extensions: all figures are SVGs; the compact and expanded heatmaps also have PDF versions.

## What each figure shows

- `bars_IG-Q`, `bars_DG-Q`, `bars_DG-G`: Paired step-chain and coroutine scores for every case in the named implementation, with panels for SCC cyclomatic, Lizard cyclomatic, custom cognitive, and clang-tidy cognitive complexity.
- `comparison_totals`: The same four metrics summed over all 25 cases, comparing step-chain and coroutine totals for each implementation.
- `comparison_scatter`: Step-chain scores versus coroutine scores for each case and implementation. Points below the equality line favor coroutines.
- `comparison_all_repos_bars`: Absolute score changes (coroutine minus step-chain) for all cases and implementations, with one panel per metric.
- `comparison_all_repos_bars_macro_variants`: The same change charts, with additional bars comparing clang-tidy scores with macros counted and ignored.
- `comparison_heatmap_compact` **(used in the paper)**: The 3.5 × 8.875 inch heatmap, grouped by task type. Cells show percentage change with absolute change in parentheses; a separate column shows implemented ordered waits.
- `comparison_heatmap_expanded`: The same data and grouping as the compact heatmap, with case names and separate relative and absolute panels.
- `comparison_heatmap_combined_by_implementation_waits_with_loc`: Relative and absolute changes sorted by each implementation's ordered-wait count. Includes code LOC alongside the four complexity metrics.
- `fig_waits_vs_cognitive_change`: Ordered-wait count versus absolute clang-tidy cognitive change, with one panel per implementation. Each point is a case; marker shapes distinguish task types and horizontal jitter reveals overlaps.
- `ordered_waits_improvement`: Mean absolute improvement and observed minimum to maximum range, grouped by ordered-wait count and implementation, for the four complexity metrics. Here improvement is step-chain minus coroutine, so positive values favor coroutines.

Changes use coroutine minus step-chain unless stated otherwise; negative values favor coroutines. Heatmaps cap relative colors at ±100%; the expanded and wait-sorted heatmaps scale absolute colors within each metric column.
Gray / `n/a` denotes an undefined percentage at a zero baseline.

Heatmaps and ordered-wait figures use clang-tidy scores with macros ignored.
The bar and scatter figures use macro-counted scores; the macro-variants figure shows both. Ignoring macros also omits complexity inside wait-macro arguments.
The three implementations share the same 25 cases, so their 75 case pairs should not be interpreted as independent cases.

## Regeneration

Run these four commands from the repository root to regenerate every figure:

```powershell
python E_metrics/figure_scripts/plot_comparison.py
python E_metrics/figure_scripts/plot_wait_order_heatmap.py
powershell -File E_metrics/figure_scripts/plot_ordered_waits_improvement.ps1
python E_metrics/figure_scripts/plot_waits_vs_cognitive_change.py
```

Keep all six scripts in `../figure_scripts/`:

| Generator | Figures |
|---|---|
| `plot_comparison.py` | All bar, scatter and total figures; also calls the compact and expanded generators |
| `plot_comparison_compact.py` | Compact heatmap and shared helpers |
| `plot_comparison_expanded.py` | Expanded heatmap |
| `plot_wait_order_heatmap.py` | Heatmap sorted by implementation waits, including LOC |
| `plot_waits_vs_cognitive_change.py` | Ordered waits versus cognitive change |
| `plot_ordered_waits_improvement.ps1` | Ordered-waits improvement |

The compact and expanded scripts can also run individually. Inputs are in `../raw_metrics/`, `../ordered_waits/`, and `../../B_setup/benchmark_specifications/mapping.csv`.

`plot_comparison.py` requires NumPy and Matplotlib; the other Python generators use the standard library. Compact and expanded PDF export requires Inkscape on `PATH` or at `C:/Program Files/Inkscape/bin/inkscape.exe`; otherwise only SVG is saved and the script reports the skipped PDF export. The PowerShell script also works with PowerShell 7 (`pwsh`).
