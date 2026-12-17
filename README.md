# Online Appendix: Toward Simpler Machine Control Programming with Stackful Coroutines

This repository is the online appendix for the paper "Toward Simpler Machine Control Programming with Stackful Coroutines." It contains:

* The full source code of the proposed coroutine library
* The generated source code used for the complexity analysis
* Details of the metrics, analysis methods, and results

## Abstract

Cyclic machine control programs commonly express sequential processes as step-chain state machines, requiring explicit states and transitions to preserve progress across scans. Coroutines offer an alternative, allowing actions and waits to be expressed as sequential code that suspends and resumes.

In this paper, we present a lightweight stackful coroutine library in C, and use it to investigate when this representation reduces application-code complexity. We compare paired implementations of 25 PLC benchmark cases across three LLM-generated code variants, checking behavioral agreement through functional and trace-matching tests.
Coroutines show statistically significant reductions in the custom cognitive-complexity metric across all three variants. Benefits are strongest for sequential tasks with ordered waits; reactive tasks show smaller benefits or increased complexity. These results support the task-dependent use of coroutines.

## Repository Structure

```text
.
├── A_coroutine_library         Source code of the coroutine library
├── B_setup                     Example specifications and reproduction prompts
├── C_implementations           Generated source code variants
├── D_verification              Verification scripts with trace comparison
├── E_metrics                   Metric collection scripts, datasets, figures
└── F_statistics                Statistical analysis and results
```

### Coroutine Library

[A_coroutine_library](A_coroutine_library/) contains the stackful coroutine library introduced in the paper, as well as its tests.

### Reproduction Material

[B_setup](B_setup/) contains the requirements for the 25 benchmark cases, their task classification, and code-generation material.
It contains the inputs for DG-Q and DG-G. However, new LLM generations are not guaranteed to reproduce identical source code.

### Sources Used for Analysis

[C_implementations](C_implementations/) contains the three generated variants: IG-Q, DG-Q, and DG-G.
Each includes paired step-chain and coroutine implementations, shared support code, and functional tests.
In each variant’s `examples/` directory, files ending in `_cr.c` contain coroutine implementations; the corresponding `.c` files contain step-chain implementations.
This is the code used in the evaluation of the paper.

### Trace Comparison

[D_verification](D_verification/README.md) contains scripts and shared instrumentation for collecting and comparing traces from the functional tests to check behavioral agreement for the tested scenarios.
The comparison covers 25 case pairs per variant, for 75 pairs in total.
Its README explains how to run the tests, generate traces, and interpret the comparison results.

### Metrics Calculations, Collected Metrics, Metric Figures

[E_metrics](E_metrics/) contains the scoring algorithms, measurement scripts, collected metric datasets, ordered-wait analysis, figures, and implementation analysis notes.
Generated figures and reproduction commands are in [figures](E_metrics/figures/).
The [expanded heatmap](E_metrics/figures/comparison_heatmap_expanded.pdf) shows case names and relative and absolute complexity changes side by side.

[![Expanded heatmap showing case names with relative and absolute complexity changes side by side](E_metrics/figures/comparison_heatmap_expanded.svg)](E_metrics/figures/comparison_heatmap_expanded.pdf)

The custom cognitive-complexity scorer is implemented in [custom_cognitive.py](E_metrics/scoring_algorithm/custom_cognitive.py).
A modified, runnable version of the Blinking LED example helps demonstrate the metrics collection in [metrics_demo](E_metrics/metrics_demo/).

### Statistical Analysis

[F_statistics](F_statistics/README.md) contains statistical analysis scripts and saved reports, including additional variants of the analysis not included in the paper.
