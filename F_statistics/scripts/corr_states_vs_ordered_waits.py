"""
Correlation: number of states in the step (cyclic) variant  vs
             number of ordered waits in the coroutine variant.

Data sources (relative to the appendix root):
  E_metrics/raw_metrics/comparison_all.csv
  step_custom_states  -> states in the step/state-machine implementation
  E_metrics/ordered_waits/ordered_waits_by_implementation.csv
  case + variant column -> implemented normal-path ordered waits

Pooled correlations are descriptive: variants reuse the same benchmark cases.
"""
import csv
import math
import os

BASE = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CSV = os.path.join(BASE, 'E_metrics', 'raw_metrics', 'comparison_all.csv')
WAITS = os.path.join(BASE, 'E_metrics', 'ordered_waits', 'ordered_waits_by_implementation.csv')
REPOS = ("IG-Q", "DG-Q", "DG-G")


def load_rows():
    """Join states and normal-path waits by explicit case and variant keys."""
    with open(WAITS, newline="", encoding="utf-8-sig") as f:
        waits = {}
        for r in csv.DictReader(f):
            case = int(r["case"])
            if case in waits:
                raise ValueError(f"Duplicate wait-count case {case}")
            waits[case] = {repo: int(r[repo]) for repo in REPOS}

    rows = {}
    with open(CSV, newline="", encoding="utf-8-sig") as f:
        for r in csv.DictReader(f):
            repo, case = r["repo"], int(r["case"])
            if repo not in REPOS or case not in range(1, 26):
                continue
            key = (repo, case)
            if key in rows:
                raise ValueError(f"Duplicate metrics row {key}")
            rows[key] = (repo, case, r["name"], int(r["step_custom_states"]), waits[case][repo])
    expected = {(repo, case) for repo in REPOS for case in range(1, 26)}
    if expected != rows.keys():
        raise ValueError(f"Missing metrics rows: {sorted(expected - rows.keys())}")
    return [rows[(repo, case)] for repo in REPOS for case in range(1, 26)]


def pearson(xs, ys):
    n = len(xs)
    mx = sum(xs) / n
    my = sum(ys) / n
    sxy = sum((x - mx) * (y - my) for x, y in zip(xs, ys))
    sxx = sum((x - mx) ** 2 for x in xs)
    syy = sum((y - my) ** 2 for y in ys)
    if sxx == 0 or syy == 0:
        return float("nan")
    return sxy / math.sqrt(sxx * syy)


def spearman(vals):
    # ranks with average ranks for ties
    order = sorted(range(len(vals)), key=lambda i: vals[i])
    ranks = [0.0] * len(vals)
    i = 0
    while i < len(vals):
        j = i
        while j + 1 < len(vals) and vals[order[j + 1]] == vals[order[i]]:
            j += 1
        avg = (i + j) / 2.0 + 1
        for k in range(i, j + 1):
            ranks[order[k]] = avg
        i = j + 1
    return ranks


def main():
    rows = load_rows()
    print("Waits = implemented normal-path ordered waits, joined by case and variant.")
    print("Pooled correlations are descriptive; variants reuse the same benchmark cases.")

    for repo in REPOS:
        sel = [(s, c) for (rp, _, _, s, c) in rows if rp == repo]
        if len(sel) < 3:
            continue
        xs = [x[0] for x in sel]
        ys = [x[1] for x in sel]
        pr = pearson(xs, ys)
        sr = pearson(spearman(xs), spearman(ys))
        n = len(sel)
        # t-stat for pearson
        if abs(pr) < 1:
            t = pr * math.sqrt((n - 2) / (1 - pr * pr))
        else:
            t = float("inf")
        print(f"{repo}: n={n}")
        print(f"  states  mean={sum(xs)/n:6.2f}  min={min(xs)}  max={max(xs)}")
        print(f"  waits   mean={sum(ys)/n:6.2f}  min={min(ys)}  max={max(ys)}")
        print(f"  pearson r = {pr:+.3f}   (t={t:+.2f}, df={n-2})")
        print(f"  spearman rho = {sr:+.3f}")
        print(f"  r^2 = {pr*pr:.3f}")
        print("  data (case, states, waits):")
        for (rp, case, name, s, c) in rows:
            if rp == repo:
                print(f"    {case:2d} {name:<22} states={s:3d}  waits={c:3d}")
        print()

    # pooled over all repos
    xs = [x[3] for x in rows]
    ys = [x[4] for x in rows]
    n = len(xs)
    pr = pearson(xs, ys)
    sr = pearson(spearman(xs), spearman(ys))
    print(f"ALL REPOS POOLED: n={n}")
    print(f"  pearson r = {pr:+.3f}   (descriptive; benchmark cases repeated across variants)")
    print(f"  spearman rho = {sr:+.3f}")
    print(f"  r^2 = {pr*pr:.3f}")


if __name__ == "__main__":
    main()
