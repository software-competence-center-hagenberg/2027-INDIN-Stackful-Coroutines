#!/usr/bin/env python3
"""Wilcoxon signed-rank analysis with three behavior-based task groups.

Implements the "Statistical Analysis" subsection of the draft:
  * For each example and variant, the paired difference
        Delta = m_coroutine - m_step
    (negative => lower complexity for the coroutine).
  * Because the paired differences are small-sample and not assumed normal,
    the Wilcoxon signed-rank test assesses whether the differences are
    systematically different from zero.
  * Medians with interquartile ranges (IQR) are reported instead of means.
  * RQ2: examples are grouped by task category and by the number of ordered
    waits, and the distribution of Delta is compared across groups
    (Kruskal-Wallis, the multi-group extension of the rank test).

Data sources (relative to this script):
  * comparison_all.csv                 - per-case step/coroutine metrics
  * ordered_waits_by_implementation.csv - implemented normal-path waits
  * ../../B_setup/benchmark_specifications/mapping.csv                     - task category per sample
Cases 01-25 in IG-Q, DG-Q, DG-G.

Grouping rules describe control behavior rather than expected metric benefit:
  * sequence-dominated: sequential and path tasks, kept as intact categories.
    The conveyor retains its sequential source category, although its ordered
    waits occur on the fault path rather than during steady running.
  * scan-based reactive: threshold, pid, alternation, speed, and counter tasks;
    outputs or control calculations are updated each scan without gating phases.
  * mixed: interlock and queue tasks combine reactive decisions with ordered
    episodes. No source category is split between behavioral groups.

This is an exploratory grouping, not a preregistered classification. Tests
retain the original asymptotic Kruskal-Wallis method and unadjusted p-values.
"""

import csv
import os

import numpy as np
from scipy import stats

ROOT = os.path.dirname(os.path.abspath(__file__))

REPOS = ["IG-Q", "DG-Q", "DG-G"]

CATEGORY_ORDER = ("sequence-dominated", "scan-based reactive", "mixed")
CATEGORY_GROUP = {
    "sequential": "sequence-dominated",
    "path": "sequence-dominated",
    "threshold": "scan-based reactive",
    "pid": "scan-based reactive",
    "alternation": "scan-based reactive",
    "speed": "scan-based reactive",
    "counter": "scan-based reactive",
    "interlock": "mixed",
    "queue": "mixed",
}

# Metric name -> (step column, coro column, delta column)
METRICS = {
    "code LOC": ("step_scc_code", "coro_scc_code", "delta_scc_code"),
    "SCC cyclomatic": ("step_scc_complexity", "coro_scc_complexity", "delta_scc_complexity"),
    "Lizard cyclomatic": ("step_lizard_cyclo", "coro_lizard_cyclo", "delta_lizard_cyclo"),
    "Custom cognitive": ("step_custom_cognitive", "coro_custom_cognitive", "delta_custom_cognitive"),
    "Clang cognitive (macros ignored)": ("cog_clangtidy_step_total_nomacro", "cog_clangtidy_coro_total_nomacro", "cog_clangtidy_delta_nomacro"),
    "Clang cognitive (macros counted)": ("cog_clangtidy_step_total", "cog_clangtidy_coro_total", "cog_delta_total"),
}


def load_categories():
    """Read mapping.csv and apply the documented behavioral grouping rules."""
    path = os.path.join(ROOT, '..', '..', 'B_setup', 'benchmark_specifications', 'mapping.csv')
    categories = {}
    with open(path, newline="", encoding="utf-8-sig") as f:
        for row in csv.DictReader(f):
            case = int(row["sample"].split("_", 1)[0])
            category = row["category"].strip()
            if case in categories:
                raise ValueError(f"Duplicate case {case} in {path}")
            if not category:
                raise ValueError(f"Empty category for case {case} in {path}")
            if category not in CATEGORY_GROUP:
                raise ValueError(f"Unknown category {category!r} for case {case} in {path}")
            categories[case] = CATEGORY_GROUP[category]
    missing = sorted(set(range(1, 26)) - categories.keys())
    if missing:
        raise ValueError(f"Missing categories for cases {missing} in {path}")
    return categories


def load():
    with open(os.path.join(ROOT, '..', '..', 'E_metrics', 'raw_metrics', 'comparison_all.csv'), newline="") as f:
        comp = {(r["repo"], int(r["case"])): r for r in csv.DictReader(f)}
    with open(os.path.join(ROOT, '..', '..', 'E_metrics', 'ordered_waits', 'ordered_waits_by_implementation.csv'), newline="") as f:
        waits = {int(r["case"]): r for r in csv.DictReader(f)}
    return comp, waits


def median_iqr(d):
    d = np.asarray(d, dtype=float)
    if d.size == 0:
        return np.nan, np.nan, np.nan, np.nan
    med = float(np.median(d))
    q1, q3 = np.percentile(d, [25, 75])
    return med, float(q1), float(q3), float(q3 - q1)


def wilcoxon(d):
    """Return (W, p_two, p_less) for the paired differences d.

    p_less is the one-sided p-value for the directional hypothesis that the
    coroutine is systematically lower (differences < 0).
    """
    d = np.asarray(d, dtype=float)
    if np.all(d == 0):
        return np.nan, np.nan, np.nan
    try:
        w2 = stats.wilcoxon(d, zero_method="wilcox", correction=True, alternative="two-sided")
        p_two = float(w2.pvalue)
        W = float(w2.statistic)
    except ValueError:
        return np.nan, np.nan, np.nan
    try:
        p_less = float(stats.wilcoxon(d, zero_method="wilcox", correction=True, alternative="less").pvalue)
    except ValueError:
        p_less = np.nan
    return W, p_two, p_less


def fmt_p(p):
    if p is None or (isinstance(p, float) and np.isnan(p)):
        return "n/a"
    if p < 0.001:
        return "<0.001"
    return f"{p:.3f}"


def main():
    comp, waits = load()
    categories = load_categories()
    category_order = CATEGORY_ORDER

    # Build per-(repo, case) delta arrays for every metric.
    deltas = {}   # (repo, metric) -> list of (case, delta)
    for repo in REPOS:
        for metric, (sc, cc, dc) in METRICS.items():
            rows = []
            for case in range(1, 26):
                r = comp[(repo, case)]
                step = float(r[sc])
                coro = float(r[cc])
                delta = float(r[dc])
                if abs((coro - step) - delta) > 1e-6:
                    raise ValueError(f"Inconsistent delta {repo} case {case} {metric}")
                rows.append((case, delta))
            deltas[(repo, metric)] = rows

    print("=" * 100)
    print("WILCOXON SIGNED-RANK TEST  -  coroutine vs step-chain (paired, per variant)")
    print("=" * 100)
    print("Delta = m_coroutine - m_step (negative => lower complexity for the coroutine).")
    print("Test: two-sided Wilcoxon signed-rank on the paired differences (H0: median Delta = 0).")
    print("Reported: median [Q1, Q3] (IQR), W statistic, two-sided p, and one-sided p (Delta < 0).")
    print()

    for repo in REPOS:
        print(f"--- {repo}  (n = 25 cases) ---")
        print(f"{'Metric':34s} {'median':>8s} {'IQR [Q1,Q3]':>20s} {'W':>7s} {'p (2-sided)':>12s} {'p (Delta<0)':>12s}")
        for metric in METRICS:
            d = [x[1] for x in deltas[(repo, metric)]]
            med, q1, q3, iqr = median_iqr(d)
            W, p_two, p_less = wilcoxon(d)
            Ws = f"{W:.0f}" if not np.isnan(W) else "n/a"
            print(f"{metric:34s} {med:8.2f} {q1:8.2f} {q3:8.2f}  {Ws:>7s} {fmt_p(p_two):>12s} {fmt_p(p_less):>12s}")
        print()

    # ---------------- RQ2a: task category ----------------
    print("=" * 100)
    print("RQ2a - Distribution of Delta by TASK CATEGORY (per variant)")
    print("Behavioral groups derived from ../../B_setup/benchmark_specifications/mapping.csv: " + " / ".join(category_order) + ".")
    print("Sequence-dominated: sequential + path (including conveyor; source categories kept intact).")
    print("Scan-based reactive: threshold + pid + alternation + speed + counter.")
    print("Mixed: interlock + queue.")
    for category in category_order:
        cases = sorted(case for case, group in categories.items() if group == category)
        print(f"  {category} (n={len(cases)}): cases " + ", ".join(f"{case:02d}" for case in cases))
    print(f"Kruskal-Wallis H tests whether the Delta distributions differ across the {len(category_order)} categories.")
    print("Exploratory analysis; asymptotic KW p-values are unadjusted for multiple testing.")
    if any(sum(group == category for group in categories.values()) < 5 for category in category_order):
        print("Some categories have fewer than five cases; interpret the asymptotic KW p-values cautiously.")
    print()
    for metric in METRICS:
        print(f"### Metric: {metric}")
        for repo in REPOS:
            groups = {category: [] for category in category_order}
            for case, d in deltas[(repo, metric)]:
                groups[categories[case]].append(d)
            parts = []
            for cat in category_order:
                g = groups[cat]
                med, q1, q3, iqr = median_iqr(g)
                if len(g) == 0:
                    parts.append(f"{cat}(n=0): -")
                else:
                    parts.append(f"{cat}(n={len(g)}): med {med:+.2f} [{q1:+.2f},{q3:+.2f}]")
            nonempty = [groups[c] for c in category_order if len(groups[c]) > 0]
            if len(nonempty) < 2:
                Hs, ps = "n/a", "n/a"
            else:
                try:
                    H, p = stats.kruskal(*nonempty)
                    Hs, ps = f"{H:.2f}", fmt_p(p)
                except ValueError:
                    Hs, ps = "n/a", "n/a"
            print(f"  {repo:20s}  " + "   ".join(parts) + f"   |  KW H={Hs}, p={ps}")
        print()

    # ---------------- RQ2b: ordered waits ----------------
    print("=" * 100)
    print("RQ2b - Distribution of Delta by NUMBER OF ORDERED WAITS (per variant)")
    print("Waits = implemented normal-path sensor/timer phase waits (per implementation).")
    print("Kruskal-Wallis H tests whether the Delta distributions differ across wait-count groups.")
    print()
    for metric in METRICS:
        print(f"### Metric: {metric}")
        for repo in REPOS:
            groups = {}
            for case, d in deltas[(repo, metric)]:
                w = int(waits[case][repo])
                groups.setdefault(w, []).append(d)
            parts = []
            for w in sorted(groups):
                g = groups[w]
                med, q1, q3, iqr = median_iqr(g)
                if len(g) == 0:
                    parts.append(f"{w}(n=0): -")
                else:
                    parts.append(f"{w}(n={len(g)}): med {med:+.2f} [{q1:+.2f},{q3:+.2f}]")
            nonempty = [groups[w] for w in sorted(groups) if len(groups[w]) > 0]
            if len(nonempty) < 2:
                Hs, ps = "n/a", "n/a"
            else:
                try:
                    H, p = stats.kruskal(*nonempty)
                    Hs, ps = f"{H:.2f}", fmt_p(p)
                except ValueError:
                    Hs, ps = "n/a", "n/a"
            print(f"  {repo:20s}  " + "   ".join(parts) + f"   |  KW H={Hs}, p={ps}")
        print()


if __name__ == "__main__":
    main()
