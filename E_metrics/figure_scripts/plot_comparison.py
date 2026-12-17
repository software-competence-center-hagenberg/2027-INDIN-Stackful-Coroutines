#!/usr/bin/env python3
"""Plot cases 01–25 for the three tested projects; requires matplotlib.

Reads the shared comparison CSV (codesamples/comparison_all.csv), which
contains every per-case metric for both variants, including the clang-tidy
cognitive measures with macros counted and with macros ignored.
Writes SVG figures to figures/.
Also generates comparison_heatmap_compact.svg at 3.5 inches wide, with
percentage and absolute changes in each cell.
Run plot_comparison_compact.py to generate only the single-column variant.
Shared coroutine runtimes and tests are excluded from the example metrics.
"""

import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.patches import Patch

ROOT = Path(__file__).resolve().parents[1]  # E_metrics
DATA = ROOT / 'raw_metrics'
OUT = ROOT / "figures"
OUT.mkdir(exist_ok=True)
PROJECTS = {
    "IG-Q": ("IG-Q", "#3366cc"),
    "DG-Q": ("DG-Q", "#109618"),
    "DG-G": ("DG-G", "#dc3912"),
}
METRICS = [
    ("scc_complexity", "scc cyclomatic"),
    ("lizard_cyclo", "Lizard cyclomatic"),
    ("custom_cognitive", "Custom cognitive (approximate)"),
    ("clangtidy", "clang-tidy cognitive (macros counted)"),
]
plt.rcParams.update({"font.size": 9, "svg.fonttype": "none"})


def read(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream))


def cases(rows):
    rows = {int(row["case"]): row for row in rows
            if row.get("case", "").isdigit() and 1 <= int(row["case"]) <= 25}
    if set(rows) != set(range(1, 26)):
        raise ValueError(f"Expected cases 01–25 in comparison_all.csv for one repo")
    return [rows[case] for case in range(1, 26)]


all_rows = read(DATA / "comparison_all.csv")
data = {repo: cases([r for r in all_rows if r.get("repo") == repo])
        for repo in PROJECTS}


def values(repo, metric, variant):
    key = (f"cog_clangtidy_{variant}_total" if metric == "clangtidy"
           else f"{variant}_{metric}")
    return np.array([float(row[key]) for row in data[repo]])


def delta(repo, metric):
    return values(repo, metric, "coro") - values(repo, metric, "step")


def nomacro_values(repo, key):
    return np.array([float(row[key]) for row in data[repo]])


def save(fig, name):
    fig.savefig(OUT / f"{name}.svg", bbox_inches="tight")
    plt.close(fig)


def legend(fig, projects=PROJECTS):
    fig.legend(handles=[Patch(color=color, label=label) for label, color in projects.values()],
               loc="upper center", bbox_to_anchor=(0.5, 0.965), ncol=len(projects))


# Scatter panels use equal axes so the equality line is meaningful.
fig, axes = plt.subplots(2, 2, figsize=(12, 10))
fig.suptitle("Step chain versus coroutine complexity — cases 01–25")
legend(fig)
for ax, (metric, label) in zip(axes.flat, METRICS):
    maximum = 1
    for repo, (_, color) in PROJECTS.items():
        step, coro = values(repo, metric, "step"), values(repo, metric, "coro")
        ax.scatter(step, coro, color=color, alpha=0.7, s=24)
        maximum = max(maximum, step.max(), coro.max())
    maximum *= 1.08
    ax.plot([0, maximum], [0, maximum], "--", color="gray", linewidth=1)
    ax.set(xlim=(0, maximum), ylim=(0, maximum), xlabel="Step chain", ylabel="Coroutine", title=label)
    ax.set_aspect("equal", adjustable="box")
    ax.grid(alpha=0.2)
fig.tight_layout(rect=(0, 0, 1, 0.92))
save(fig, "comparison_scatter")

# Aggregate totals and per-project case bars.
for repo in [None, *PROJECTS]:
    fig, axes = plt.subplots(2, 2, figsize=(13, 8))
    title = "Aggregate complexity totals" if repo is None else PROJECTS[repo][0]
    fig.suptitle(f"{title} — cases 01–25")
    for ax, (metric, label) in zip(axes.flat, METRICS):
        if repo is None:
            step = [values(p, metric, "step").sum() for p in PROJECTS]
            coro = [values(p, metric, "coro").sum() for p in PROJECTS]
            tick_labels = [label for label, _ in PROJECTS.values()]
        else:
            step, coro = values(repo, metric, "step"), values(repo, metric, "coro")
            tick_labels = [f"{case:02d}" for case in range(1, 26)]
        x = np.arange(len(step))
        bars = ax.bar(x - 0.2, step, 0.4, color="#888888", label="Step chain")
        other = ax.bar(x + 0.2, coro, 0.4, color="#dc3912", label="Coroutine")
        if repo is None:
            ax.bar_label(bars, padding=3, fmt="%.0f")
            ax.bar_label(other, padding=3, fmt="%.0f")
        ax.set_xticks(x, tick_labels, fontsize=8)
        ax.set_title(label)
        ax.set_ylim(top=max(max(step), max(coro), 1) * 1.18)
        ax.grid(axis="y", alpha=0.2)
    handles, labels = axes.flat[0].get_legend_handles_labels()
    fig.legend(handles, labels, loc="lower center", ncol=2)
    fig.tight_layout(rect=(0, 0.05, 1, 0.95))
    save(fig, "comparison_totals" if repo is None else f"bars_{repo}")

# Combined change charts, including macro variants for every project.
for with_macros in (False, True):
    fig, axes = plt.subplots(2, 2, figsize=(19, 36 if with_macros else 22))
    fig.suptitle("Coroutine minus step chain — cases 01–25" +
                 ("\nCognitive panel: solid = macros counted; pale = macros ignored" if with_macros else ""))
    legend(fig)
    for ax, (metric, label) in zip(axes.flat, METRICS):
        records = []
        for i in range(25):
            for repo, (repo_label, color) in PROJECTS.items():
                row = data[repo][i]
                base = f'{i+1:02d} {row["name"]} / {repo_label}'
                records.append((base, delta(repo, metric)[i], color, 1))
                if with_macros and metric == "clangtidy":
                    records[-1] = (base + " / counted", records[-1][1], color, 1)
                    records.append((base + " / ignored", nomacro_values(repo, "cog_clangtidy_delta_nomacro")[i], color, 0.35))
        for i, (_, value, color, alpha) in enumerate(records):
            ax.barh(i, value, color=color, alpha=alpha, height=0.7)
        ax.set_yticks(range(len(records)), [r[0] for r in records], fontsize=6)
        ax.invert_yaxis()
        ax.axvline(0, color="black", linewidth=0.7)
        ax.grid(axis="x", alpha=0.2)
        ax.set_title(label.replace(" (macros counted)", "") if with_macros else label)
        ax.set_xlabel("Negative = lower coroutine score; positive = higher")
    fig.tight_layout(rect=(0, 0, 1, 0.94))
    save(fig, "comparison_all_repos_bars" + ("_macro_variants" if with_macros else ""))

from plot_comparison_compact import main as compact_heatmap

compact_heatmap()

from plot_comparison_expanded import main as expanded_heatmap

expanded_heatmap()

print(f"Wrote SVG charts for {', '.join(PROJECTS)} (25 cases each) to {OUT}")
