#!/usr/bin/env python3
"""Generate the paper's 3.5-inch compact heatmap as SVG and, with Inkscape, PDF.

Run directly for just this figure; plot_comparison.py also calls main().
Colors encode percentage change; parentheses contain the signed score delta.
"""

import csv
import html
import math
import shutil
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]  # E_metrics
DATA = ROOT / 'raw_metrics'
MAPPING = ROOT.parent / 'B_setup' / 'benchmark_specifications' / 'mapping.csv'
REPOS = ("IG-Q", "DG-Q", "DG-G")
REPO_LABELS = {"IG-Q": "IG-Q", "DG-Q": "DG-Q",
               "DG-G": "DG-G"}
METRICS = ("scc_complexity", "lizard_cyclo", "custom_cognitive", "clangtidy")
BLUE_START, BLUE_END = (180, 210, 255), (65, 135, 215)
GROUPS = (
    ("sequence-dominated", ("sequential", "path"), 12),
    ("scan-based reactive", ("pid", "reactive control"), 9),
    ("mixed", ("interlock", "queue"), 4),
)


def read_csv(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream))


def rect(x, y, width, height, fill):
    return f'<rect x="{x}" y="{y}" width="{width}" height="{height}" fill="{fill}"/>'


def text(x, y, value, size=4.1, anchor="middle", fill="#000", extra=""):
    return (f'<text x="{x}" y="{y}" font-size="{size}" text-anchor="{anchor}" '
            f'dominant-baseline="middle" fill="{fill}" {extra}>'
            f'{html.escape(str(value))}</text>')


def blend(start, end, fraction):
    # Match JavaScript's rounding for these nonnegative RGB components.
    components = (math.floor(a + fraction * (b - a) + 0.5) for a, b in zip(start, end))
    return "rgb(" + ",".join(map(str, components)) + ")"


def color(value):
    if not math.isfinite(value):
        return "#d9d9d9"
    if value == 0:
        return "#fff"
    fraction = (min(100, math.ceil(abs(value))) - 1) / 99
    return blend(BLUE_START, BLUE_END, fraction) if value < 0 else blend((255, 255, 0), (255, 0, 0), fraction)


def signed(value):
    # Match Math.round, including its behavior for negative halves.
    rounded = math.floor(value + 0.5)
    return f"{'+' if value >= 0 else ''}{rounded}"


def load_data():
    records = {(row["repo"], int(row["case"])): row
               for row in read_csv(DATA / "comparison_all.csv")
               if row["repo"] in REPOS and row["case"].isdigit()}
    waits = {int(row["case"]): row for row in read_csv(ROOT / "ordered_waits" / "ordered_waits_by_implementation.csv")}
    categories = []
    for row in read_csv(MAPPING):
        category = row["category"].strip()
        if category in {"alternation", "counter", "speed", "threshold"}:
            category = "reactive control"
        categories.append((category, int(row["sample"].split("_", 1)[0])))
    subgroup_order = {category: (group_index, category_index)
                      for group_index, (_, subgroups, _) in enumerate(GROUPS)
                      for category_index, category in enumerate(subgroups)}
    categories.sort(key=lambda item: (*subgroup_order[item[0]], item[1]))
    if len(categories) != 25 or {case for _, case in categories} != set(range(1, 26)):
        raise ValueError("Expected 25 distinct cases")
    for group, subgroups, expected_count in GROUPS:
        if sum(category in subgroups for category, _ in categories) != expected_count:
            raise ValueError(f"Expected {expected_count} cases in {group}")

    return records, waits, categories, subgroup_order


def main():
    records, waits, categories, subgroup_order = load_data()
    svg = ['<svg xmlns="http://www.w3.org/2000/svg" width="3.5in" height="8.875in" viewBox="0 0 252 639">',
           '<title>Coroutine change relative to step-chain</title>',
           '<desc>All 25 cases and three implementations. Cells show percentage change '
           'and signed absolute score change. Negative changes are blue; positive changes '
           'are yellow to red. Gray denotes an undefined percentage at a zero baseline.</desc>',
           '<rect width="252" height="639" fill="white"/>', '<g font-family="Arial, sans-serif">']
    x0, y0, cell_w, wait_w, row_h = 52, 30, 44.5, 18, 7.5
    svg.extend((text(24, 17, "Case", 5.5, extra='transform="rotate(-90 24 17)"'),
                text(42, 17, "Variant", 5.5, extra='transform="rotate(-90 42 17)"')))
    for j, header in enumerate(("|Waits", "scc|cyclomatic", "Lizard|cyclomatic", "Custom|cognitive", "clang-tidy|cognitive")):
        center = x0 + wait_w / 2 if j == 0 else x0 + wait_w + (j - .5) * cell_w
        for i, part in enumerate(header.split("|")):
            svg.append(text(center, 15 + i * 7, part, 6))
    max_wait = max(int(row[repo]) for row in waits.values() for repo in REPOS)

    group_start = 0
    for group, _, count in GROUPS:
        y = y0 + (group_start + count / 2) * 3 * row_h
        svg.append(text(5, y, f"{group.capitalize()} (n = {count})", 6,
                        extra=f'transform="rotate(-90 5 {y})"'))
        group_start += count

    for k, (category, case) in enumerate(categories):
        if k == 0 or category != categories[k - 1][0]:
            end = k + 1
            while end < len(categories) and categories[end][0] == category:
                end += 1
            y = y0 + (k + end) * 1.5 * row_h
            category_label = "PID" if category == "pid" else category.capitalize()
            svg.append(text(14, y, category_label, 6, extra=f'transform="rotate(-90 14 {y})"'))
        svg.append(text(24, y0 + (k * 3 + 1.5) * row_h, f"{case:02d}", 5.5))
        for ri, repo in enumerate(REPOS):
            row = records[repo, case]
            y = y0 + (k * 3 + ri) * row_h
            svg.append(text(x0 - 3, y + row_h / 2, REPO_LABELS[repo], 5.5, "end"))
            count = int(waits[case][repo])
            fraction = (count - 1) / (max_wait - 1) if count and max_wait > 1 else 0
            wait_color = blend(BLUE_START, BLUE_END, fraction) if count else "#fff"
            svg.extend((rect(x0, y, wait_w, row_h, wait_color),
                        text(x0 + wait_w / 2, y + row_h / 2, count, 5.5)))
            for j, metric in enumerate(METRICS):
                step_key = "cog_clangtidy_step_total_nomacro" if metric == "clangtidy" else f"step_{metric}"
                coro_key = "cog_clangtidy_coro_total_nomacro" if metric == "clangtidy" else f"coro_{metric}"
                step, coro = float(row[step_key]), float(row[coro_key])
                if not math.isfinite(step) or not math.isfinite(coro):
                    raise ValueError(f"Invalid metric for {repo}, case {case}")
                delta = coro - step
                percent = 100 * delta / step if step else math.nan
                label = f'{signed(percent) + "%" if math.isfinite(percent) else "n/a"} ({signed(delta)})'
                x = x0 + wait_w + j * cell_w
                svg.extend((rect(x, y, cell_w, row_h, color(percent)),
                            text(x + cell_w / 2, y + row_h / 2, label, 5.5)))
        if k:
            previous = categories[k - 1][0]
            group_boundary = subgroup_order[category][0] != subgroup_order[previous][0]
            subgroup_boundary = category != previous
            width = 1 if group_boundary else .6 if subgroup_boundary else .25
            # Each boundary includes its own labels, preserving spanning labels
            # for the larger groups to its left.
            line_left = 1 if group_boundary else 10 if subgroup_boundary else 20
            svg.append(f'<path d="M{line_left} {y0 + k * 3 * row_h}h{x0 + wait_w + 4 * cell_w - line_left}" stroke="black" stroke-width="{width}"/>')

    svg.append(f'<path d="M{x0 + wait_w} {y0}v{75 * row_h}" stroke="black" stroke-width=".5"/>')
    bar_width = 130
    bar_center = x0 + wait_w + 2 * cell_w
    bar_left = bar_center - bar_width / 2
    bin_width = bar_width / 201
    for i in range(-100, 101):
        svg.append(rect(bar_left + (i + 100) * bin_width, 601, bin_width, 5, color(i)))
    for i, value in enumerate((-100, 0, 100)):
        svg.append(text(bar_left + i * bar_width / 2, 612, value, 5.5))
    legend_label_x = (x0 + wait_w) / 2
    svg.extend((text(legend_label_x, 603.5, "% change", 5.5),
                text(legend_label_x, 612, "±100% cap", 5.5),
                text(126, 623, "Cells: % change (score change), coroutine − step-chain.", 5.5),
                text(126, 631, "Negative favors coroutines. Waits: implemented normal-path ordered waits.", 5.5),
                "</g></svg>"))
    save_figure("comparison_heatmap_compact", "\n".join(svg))


def save_figure(stem, svg):
    out = ROOT / "figures" / (stem + ".svg")
    out.parent.mkdir(exist_ok=True)
    out.write_text(svg, encoding="utf-8")
    inkscape = shutil.which("inkscape")
    if inkscape is None:
        candidate = Path("C:/Program Files/Inkscape/bin/inkscape.exe")
        if candidate.is_file():
            inkscape = str(candidate)
    if inkscape:
        pdf = out.with_suffix(".pdf")
        subprocess.run([inkscape, str(out), "--export-area-page",
                        f"--export-filename={pdf}"], check=True)
        if not pdf.is_file() or not pdf.stat().st_size:
            raise RuntimeError(f"Export did not create {pdf}")
        print(f"Wrote {pdf}")
    else:
        print("Inkscape unavailable; SVG generated, PDF export skipped.")
    print(f"Wrote {out}")


if __name__ == "__main__":
    main()
