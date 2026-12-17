#!/usr/bin/env python3
"""Plot percentage and absolute changes, ordered by implemented phase waits.

Uses only the Python standard library for SVG output. Run from any directory with Python 3.9 or newer.
"""

import csv
import html
import math
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]  # E_metrics
DATA = ROOT / 'raw_metrics'
OUT = ROOT / "figures"
NAME = "comparison_heatmap_combined_by_implementation_waits_with_loc"
REPOS = (
    ("IG-Q", "IG-Q", "#3366cc"),
    ("DG-Q", "DG-Q", "#109618"),
    ("DG-G", "DG-G", "#dc3912"),
)
METRICS = (
    ("Code LOC", "step_scc_code", "coro_scc_code"),
    ("SCC cyclo", "step_scc_complexity", "coro_scc_complexity"),
    ("Lizard cyclo", "step_lizard_cyclo", "coro_lizard_cyclo"),
    ("Custom cognitive", "step_custom_cognitive", "coro_custom_cognitive"),
    ("clang cognitive*", "cog_clangtidy_step_total_nomacro",
     "cog_clangtidy_coro_total_nomacro"),
)


def read_csv(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream))


def records():
    counts = {}
    for row in read_csv(ROOT / "ordered_waits" / "ordered_waits_by_implementation.csv"):
        case = int(row["case"])
        for repo, _, _ in REPOS:
            key = (repo, case)
            if key in counts:
                raise ValueError(f"Duplicate wait count: {key}")
            counts[key] = int(row[repo])
            if counts[key] < 0:
                raise ValueError(f"Negative wait count: {key}")

    results = []
    seen = set()
    valid_repos = {repo for repo, _, _ in REPOS}
    for row in read_csv(DATA / "comparison_all.csv"):
        repo, case = row["repo"], int(row["case"])
        if repo not in valid_repos or not 1 <= case <= 25:
            continue
        key = (repo, case)
        if key in seen:
            raise ValueError(f"Duplicate metric row: {key}")
        seen.add(key)
        results.append((counts[key], case, repo, row))

    expected = {(repo, case) for repo, _, _ in REPOS for case in range(1, 26)}
    if set(counts) != expected or seen != expected:
        raise ValueError("Both CSV files must cover cases 01–25 in all three repos")
    repo_order = {repo: index for index, (repo, _, _) in enumerate(REPOS)}
    return sorted(results, key=lambda item: (item[0], item[1], repo_order[item[2]]))


def rgb_hex(values):
    return "#" + "".join(f"{round(channel):02x}" for channel in values)


def color(value, maximum):
    """Zero is white; ±1 start the two nonzero gradients."""
    if not math.isfinite(value):
        return "#d9d9d9"
    if value == 0:
        return "#ffffff"
    fraction = min(1.0, max(0.0, (abs(value) - 1) / max(1, maximum - 1)))
    start, end = ((180, 210, 255), (0, 35, 170)) if value < 0 else (
        (255, 255, 0), (255, 0, 0))
    return rgb_hex([a + fraction * (b - a) for a, b in zip(start, end)])


def text(x, y, content, *, size=12, anchor="start", fill="#222", weight=None):
    style = f' font-weight="{weight}"' if weight else ""
    return (f'<text x="{x}" y="{y}" text-anchor="{anchor}" fill="{fill}" '
            f'font-size="{size}"{style}>{html.escape(str(content))}</text>')


def rect(x, y, width, height, fill, stroke="#e4e4e4"):
    return (f'<rect x="{x}" y="{y}" width="{width}" height="{height}" '
            f'fill="{fill}" stroke="{stroke}" stroke-width="0.5"/>')


def main():
    rows = records()
    percent, absolute = [], []
    for _, _, _, row in rows:
        pairs = [(float(row[step]), float(row[coro])) for _, step, coro in METRICS]
        absolute.append([coro - step for step, coro in pairs])
        percent.append([100 * (coro - step) / step if step else math.nan
                        for step, coro in pairs])
    abs_limits = [max(1, math.ceil(max(abs(row[col]) for row in absolute)))
                  for col in range(len(METRICS))]

    row_height = 26
    top = 175
    left = 16
    label_width = 402
    wait_width = 55
    cell_width = 91
    gap = 18
    wait_x = left + label_width
    percent_x = wait_x + wait_width + gap
    absolute_x = percent_x + len(METRICS) * cell_width + gap
    width = absolute_x + len(METRICS) * cell_width + 25
    height = top + len(rows) * row_height + 108

    svg = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" '
           f'height="{height}" viewBox="0 0 {width} {height}">',
           rect(0, 0, width, height, "white", "white"),
           '<g font-family="Arial, sans-serif">',
           text(left, 31, "Coroutine minus step chain — ordered by implemented waits",
                size=20, weight="bold"),
           text(left, 55, "Cases 01–25 · three reproductions · negative = lower coroutine value",
                size=13)]
    legend_x = left
    for _, repo_label, repo_color in REPOS:
        svg.append(rect(legend_x, 72, 13, 13, repo_color, repo_color))
        svg.append(text(legend_x + 19, 83, repo_label, size=12))
        legend_x += 100

    svg.extend((text(percent_x + 2.5 * cell_width, 105,
                     "Percentage change", size=15, anchor="middle", weight="bold"),
                text(absolute_x + 2.5 * cell_width, 105,
                     "Absolute change", size=15, anchor="middle", weight="bold"),
                text(left, 151, "Case / implementation", size=12, weight="bold"),
                text(wait_x + wait_width / 2, 151, "Waits", size=12,
                     anchor="middle", weight="bold")))
    for column, (metric, _, _) in enumerate(METRICS):
        svg.append(text(percent_x + (column + 0.5) * cell_width, 151,
                        metric, size=11, anchor="middle", weight="bold"))
        svg.append(text(absolute_x + (column + 0.5) * cell_width, 151,
                        metric, size=11, anchor="middle", weight="bold"))

    max_wait = max(item[0] for item in rows)
    for index, (waits, case, repo, row) in enumerate(rows):
        y = top + index * row_height
        if index == 0 or rows[index - 1][0] != waits:
            svg.append(f'<line x1="{left}" x2="{width - 25}" y1="{y - 1}" '
                       f'y2="{y - 1}" stroke="#222" stroke-width="2"/>')
        repo_label, repo_color = next((label, color_code) for key, label, color_code
                                      in REPOS if key == repo)
        svg.append(rect(left, y, 5, row_height, repo_color, repo_color))
        label = f'{case:02d} {row["name"].replace("_", " ")} / {repo_label}'
        svg.append(text(left + 12, y + 17, label, size=11))
        wait_fill = color(-waits, max_wait)
        svg.append(rect(wait_x, y, wait_width, row_height, wait_fill))
        svg.append(text(wait_x + wait_width / 2, y + 17, waits, size=11,
                        anchor="middle", fill="white" if waits >= 3 else "#222"))
        for values, start_x, limits, suffix in (
            (percent[index], percent_x, [100] * len(METRICS), "%"),
            (absolute[index], absolute_x, abs_limits, ""),
        ):
            for column, value in enumerate(values):
                fill = color(value, limits[column])
                x = start_x + column * cell_width
                svg.append(rect(x, y, cell_width, row_height, fill))
                if not math.isfinite(value):
                    label_value = "n/a"
                elif suffix and 0 < abs(value) < 1:
                    label_value = f"{value:+.1f}{suffix}"
                else:
                    label_value = f"{value:+.0f}{suffix}"
                text_color = "white" if value < 0 and abs(value) >= 0.65 * limits[column] else "#222"
                svg.append(text(x + cell_width / 2, y + 17, label_value,
                                size=11, anchor="middle", fill=text_color))

    footer_y = top + len(rows) * row_height + 26
    svg.append(text(left, footer_y,
                    "White = zero · blue = reduction · yellow (+1) to red = increase · gray = undefined %",
                    size=12))
    svg.append(text(left, footer_y + 20,
                    "Absolute colors are scaled within each metric column; labels show the actual change.",
                    size=12))
    svg.append(text(left, footer_y + 40,
                    "* clang-tidy cognitive complexity with macro expansions ignored. Waits exclude triggers, scan yields and fault paths.",
                    size=12))
    svg.extend(("</g>", "</svg>"))

    OUT.mkdir(exist_ok=True)
    svg_path = OUT / f"{NAME}.svg"
    svg_path.write_text("\n".join(svg) + "\n", encoding="utf-8")
    print(f"Wrote {svg_path}")


if __name__ == "__main__":
    main()
