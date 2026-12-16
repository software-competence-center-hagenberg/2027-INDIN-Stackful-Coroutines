"""Exploratory analysis by mapping.csv category.

A) Step states versus implemented normal-path ordered waits within each group.
B) Per-group state-count summaries and a pooled one-way ANOVA.

Categories use the numeric prefix of mapping.csv's sample field (01 -> case 1).
States and waits are joined by case and variant by load_rows(). Pooled results
reuse benchmark cases across variants; ANOVA p-values are nominal and should
not be interpreted as evidence from independent benchmark observations.
"""
import csv
import math
import os

from corr_states_vs_ordered_waits import BASE, load_rows, pearson, spearman

MAPPING = os.path.join(BASE, 'B_setup', 'benchmark_specifications', 'mapping.csv')


def _betacf(a, b, x):
    """Continued fraction for the regularized incomplete beta function."""
    max_iterations, epsilon, minimum = 200, 3e-9, 1e-300
    qab, qap, qam = a + b, a + 1.0, a - 1.0
    c = 1.0
    d = 1.0 - qab * x / qap
    if abs(d) < minimum:
        d = minimum
    d = 1.0 / d
    h = d
    for m in range(1, max_iterations + 1):
        m2 = 2 * m
        for aa in (m * (b - m) * x / ((qam + m2) * (a + m2)),
                   -(a + m) * (qab + m) * x / ((a + m2) * (qap + m2))):
            d = 1.0 + aa * d
            if abs(d) < minimum:
                d = minimum
            c = 1.0 + aa / c
            if abs(c) < minimum:
                c = minimum
            d = 1.0 / d
            change = d * c
            h *= change
        if abs(change - 1.0) < epsilon:
            return h
    raise ArithmeticError("Incomplete beta continued fraction did not converge")


def f_distribution_tail(f_stat, df1, df2):
    """P(F >= f_stat) via the regularized incomplete beta function."""
    x = df2 / (df2 + df1 * f_stat)
    if x <= 0:
        return 0.0
    if x >= 1:
        return 1.0
    a, b = df2 / 2.0, df1 / 2.0
    log_beta = math.lgamma(a) + math.lgamma(b) - math.lgamma(a + b)
    front = math.exp(a * math.log(x) + b * math.log1p(-x) - log_beta)
    if x < (a + 1) / (a + b + 2):
        return front * _betacf(a, b, x) / a
    return 1.0 - front * _betacf(b, a, 1 - x) / b


def load_categories():
    groups = {}
    with open(MAPPING, newline="", encoding="utf-8-sig") as f:
        for r in csv.DictReader(f):
            case = int(r["sample"].split("_", 1)[0])
            if case in groups:
                raise ValueError(f"Duplicate mapping case {case}")
            category = r["category"].strip()
            if not category:
                raise ValueError(f"Empty category for case {case}")
            groups[case] = category
    missing = set(range(1, 26)) - groups.keys()
    if missing:
        raise ValueError(f"Missing categories for cases {sorted(missing)}")
    return groups


def main():
    categories = load_categories()
    by_group = {}
    for repo, case, name, states, waits in load_rows():
        by_group.setdefault(categories[case], []).append((repo, case, name, states, waits))

    print("Waits = implemented normal-path ordered waits, joined by case and variant.")
    print("Pooled results are exploratory; variants reuse the same benchmark cases.")
    print("=" * 78)
    print("A) WITHIN-GROUP CORRELATION: step states vs coro ordered waits")
    print("=" * 78)
    all_s, all_c = [], []
    for group, items in sorted(by_group.items()):
        xs, ys = [x[3] for x in items], [x[4] for x in items]
        all_s.extend(xs)
        all_c.extend(ys)
        if len(items) < 3 or len(set(xs)) < 2 or len(set(ys)) < 2:
            print(f"{group:<12} n={len(items):2d}  constant column or too few cases -> correlation undefined")
        else:
            print(f"{group:<12} n={len(items):2d}  states mean={sum(xs)/len(xs):5.2f}  "
                  f"waits mean={sum(ys)/len(ys):5.2f}  pearson r={pearson(xs, ys):+.3f}  "
                  f"spearman={pearson(spearman(xs), spearman(ys)):+.3f}")
        for repo, case, name, states, waits in items:
            print(f"    {repo:<18} case {case:2d} {name:<22} states={states:3d}  waits={waits:3d}")
        print()

    print(f"POOLED (all groups): n={len(all_s)}  pearson r={pearson(all_s, all_c):+.3f}  "
          f"spearman={pearson(spearman(all_s), spearman(all_c)):+.3f}")
    print()
    print("=" * 78)
    print("B) GROUP DIFFERENCES IN STATE COUNT (pooled over repos)")
    print("=" * 78)
    samples = {}
    for group, items in sorted(by_group.items()):
        ss, ww = [x[3] for x in items], [x[4] for x in items]
        samples[group] = ss
        n = len(ss)
        mean = sum(ss) / n
        sd = math.sqrt(sum((x - mean) ** 2 for x in ss) / (n - 1)) if n > 1 else 0.0
        print(f"{group:<12} n={n:2d}  states: mean={mean:5.2f} sd={sd:5.2f} "
              f"min={min(ss):2d} max={max(ss):2d}   waits mean={sum(ww)/n:5.1f}")

    grand_mean = sum(all_s) / len(all_s)
    between = sum(len(ss) * (sum(ss) / len(ss) - grand_mean) ** 2 for ss in samples.values())
    within = sum(sum((x - sum(ss) / len(ss)) ** 2 for x in ss) for ss in samples.values())
    if len(samples) < 2 or len(all_s) <= len(samples) or within == 0:
        print("\nANOVA skipped (degenerate)")
        return
    f_stat = (between / (len(samples) - 1)) / (within / (len(all_s) - len(samples)))
    p = f_distribution_tail(f_stat, len(samples) - 1, len(all_s) - len(samples))
    print(f"\none-way ANOVA over groups: F({len(samples)-1},{len(all_s)-len(samples)}) "
          f"= {f_stat:.2f}  p = {p:.4g}")
    print("Nominal, unadjusted p-value; repeated benchmark cases across variants limit inference.")


if __name__ == "__main__":
    main()
