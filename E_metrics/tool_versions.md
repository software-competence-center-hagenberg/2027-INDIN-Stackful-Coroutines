# Tool Versions

| Tool | Version / Source | Notes |
|------|-----------------|-------|
| scc  | BenBoyter/scc (winget) | LOC and cyclomatic complexity |
| lizard | python -m lizard | Cyclomatic complexity (cross-check) |
| clang-tidy | LLVM clang-tidy | Cognitive complexity, macros ignored |
| MSVC | 19.44 (Visual Studio 2022), x64 Release | Build and test |
| CMake | 3.23+ | Build system |
| Python | 3.10+ | Metrics and analysis scripts |
| Ninja | (CMake generator) | Build backend |

The custom cognitive complexity scorer (`scoring_algorithm/custom_cognitive.py`)
is a source-text heuristic inspired by the SonarQube cognitive
complexity score. It increases with control-flow constructs and nesting depth.
It is imported by `metrics.py` and can also be run standalone.

The clang-tidy cognitive score uses
`readability-function-cognitive-complexity` with `IgnoreMacros: true`
as the primary setting (macros ignored) and `IgnoreMacros: false` as a
sensitivity check. The base clang-tidy configuration is
`measurement_scripts/.clang-tidy` (only the cognitive-complexity check
enabled, threshold 0); the `IgnoreMacros` option is passed per run by the
measurement scripts.

## Reproduce the complete metrics dataset

From the appendix root, with scc and clang-tidy available and PowerShell installed:

```powershell
python -m pip install lizard numpy matplotlib
python E_metrics/measurement_scripts/refresh.py --output-dir _metrics_refresh_run
```

The output directory must not already exist. The wrapper runs
`run_metrics.ps1 -Csv` and `compare_variants.py` for IG-Q, DG-Q, and DG-G,
using the same Python interpreter throughout. It validates all 75 paired cases,
merges the fresh data, and regenerates wait summaries and figures. It uses the
retained mapping and manually recorded ordered-wait counts as inputs.

The output is a separate bundle containing `E_metrics/raw_metrics/`,
`E_metrics/ordered_waits/`, `E_metrics/heatmap/`, command logs, and a
`manifest.json` with tool versions, source revision when available, and input
hashes. The manifest reports `complete` only after all steps succeed; failures
leave a `failed` manifest and logs for diagnosis. Compare the bundle with the
retained results before replacing them. Omitting `--output-dir` creates a new
UTC-stamped directory under `_metrics_refresh/`.

The measurement runner may generate `compile_commands.json` and `.clang-tidy`
in the selected implementation directories. Retained metric CSVs, figures, and
statistical results are not overwritten or recomputed by this command.

Regression checks (no measurement tools required):

```powershell
python -m unittest discover -s E_metrics/measurement_scripts -p "test_*.py"
```

