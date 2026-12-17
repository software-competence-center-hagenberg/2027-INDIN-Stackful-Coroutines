#!/usr/bin/env python3
"""Generate an IEEE two-column figure from the checked-in comparison CSVs.

Uses only the Python standard library for SVG output. Run from any working directory.
"""

import csv
import html
from pathlib import Path

HERE = Path(__file__).resolve().parent
BASE = HERE.parent  # E_metrics
OUT = BASE / "figures"
WIDTH = 7.16 * 72  # IEEE two-column width in points
PROJECTS = (("IG-Q", "IG-Q"), ("DG-Q", "DG-Q"),
            ("DG-G", "DG-G"))
REACTIVE = {"alternation", "counter", "speed", "threshold"}
CATEGORIES = ("sequential", "path", "queue", "reactive control", "interlock", "pid")


def csv_rows(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream))


def load():
    categories = {}
    for row in csv_rows(BASE.parent / "B_setup" / "benchmark_specifications" / "mapping.csv"):
        case = int(row["sample"].split("_", 1)[0])
        if case in categories:
            raise ValueError(f"Duplicate category: {case:02d}")
        raw = row["category"].strip()
        categories[case] = "reactive control" if raw in REACTIVE else raw
    if set(categories) != set(range(1, 26)) or set(categories.values()) != set(CATEGORIES):
        raise ValueError("Unexpected case/category mapping")

    waits = {}
    for row in csv_rows(BASE / "ordered_waits" / "ordered_waits_by_implementation.csv"):
        case = int(row["case"])
        for repo, _ in PROJECTS:
            key = (repo, case)
            if key in waits:
                raise ValueError(f"Duplicate wait count: {key}")
            waits[key] = int(row[repo])
            if waits[key] < 0:
                raise ValueError(f"Negative wait count: {key}")

    values = {}
    for row in csv_rows(BASE / "raw_metrics" / "comparison_all.csv"):
        if not row["case"].isdigit():
            continue
        case, repo = int(row["case"]), row["repo"]
        if not 1 <= case <= 25 or repo not in dict(PROJECTS):
            continue
        key = (repo, case)
        if key in values:
            raise ValueError(f"Duplicate comparison: {key}")
        step = int(row["cog_clangtidy_step_total_nomacro"])
        coro = int(row["cog_clangtidy_coro_total_nomacro"])
        values[key] = coro - step
        if values[key] != int(row["cog_clangtidy_delta_nomacro"]):
            raise ValueError(f"Inconsistent delta: {key}")
    expected = {(repo, case) for repo, _ in PROJECTS for case in range(1, 26)}
    if set(waits) != expected or set(values) != expected:
        raise ValueError("Data must cover all 25 cases in all three implementations")
    return categories, waits, values


def text(x, y, label, size=9, anchor="start", bold=False, extra=""):
    weight = "bold" if bold else "normal"
    return (f'<text x="{x:.2f}" y="{y:.2f}" font-size="{size}" '
            f'text-anchor="{anchor}" font-weight="{weight}" {extra}>'
            f'{html.escape(str(label))}</text>')


def begin(height):
    return [f'<svg xmlns="http://www.w3.org/2000/svg" width="7.16in" '
            f'height="{height/72:.4f}in" viewBox="0 0 {WIDTH:.2f} {height:.2f}">',
            '<rect width="100%" height="100%" fill="white"/>',
            '<style>text{font-family:Arial,Helvetica,sans-serif;fill:#171717} '
            '.axis{stroke:#333;stroke-width:.75} .grid{stroke:#ddd;stroke-width:.5} '
            '.zero{stroke:#555;stroke-width:1;stroke-dasharray:3 2}</style>']


def marker(x, y, kind, radius=2.8):
    stroke = 'stroke="#222" stroke-width=".8"'
    if kind == "workflow":
        return f'<circle cx="{x:.2f}" cy="{y:.2f}" r="{radius}" fill="#222" {stroke}/>'
    if kind == "reactive":
        return (f'<rect x="{x-radius:.2f}" y="{y-radius:.2f}" width="{2*radius}" '
                f'height="{2*radius}" fill="white" {stroke}/>')
    points = (f'{x:.2f},{y-radius-.5:.2f} {x-radius-.4:.2f},{y+radius:.2f} '
              f'{x+radius+.4:.2f},{y+radius:.2f}')
    return f'<polygon points="{points}" fill="#999" {stroke}/>'


def kind(category):
    if category in {"sequential", "path", "queue"}:
        return "workflow"
    return "reactive" if category == "reactive control" else "other"


def waits_figure(categories, waits, values):
    """One panel per implementation, with shared −30…+10 score axis."""
    lines = begin(286)
    lines.append(text(WIDTH / 2, 13, "Ordered waits and cognitive complexity change", 10, "middle", True))
    top, bottom, width = 29, 212, 124
    lefts = (47, 211, 375)

    def y_for(delta):
        return bottom - (delta + 30) * (bottom - top) / 40

    for (repo, name), left in zip(PROJECTS, lefts):
        lines.append(text(left + width / 2, 25, name, 9.5, "middle", True))
        for tick in (-30, -20, -10, 0, 10):
            y = y_for(tick)
            line_class = "zero" if tick == 0 else "grid"
            lines.append(f'<line x1="{left}" x2="{left+width}" y1="{y:.2f}" y2="{y:.2f}" class="{line_class}"/>')
            if left == lefts[0]:
                lines.append(text(left - 5, y + 3, f"{tick:+d}" if tick else "0", 9, "end"))
        for x1, y1, x2, y2 in ((left, top, left, bottom), (left, bottom, left + width, bottom)):
            lines.append(f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" class="axis"/>')
        for tick in range(5):
            x = left + tick * width / 4
            lines.append(f'<line x1="{x:.2f}" x2="{x:.2f}" y1="{bottom}" y2="{bottom+3}" class="axis"/>')
            lines.append(text(x, bottom + 14, tick, 9, "middle"))
        for case in sorted(range(1, 26), key=lambda c: (-values[(repo, c)], c)):
            count, delta = waits[(repo, case)], values[(repo, case)]
            # Jitter is horizontal only; edge values stay inside the axes.
            index = (case * 17) % 9
            if count == 0:
                jitter = .12 + index * .025
            elif count == 4:
                jitter = -.12 - index * .025
            else:
                jitter = (index - 4) * .0325
            x = left + (count + jitter) * width / 4
            lines.append(marker(x, y_for(delta), kind(categories[case])))

    lines.append(text(15, 121, "Δ cognitive score", 9, "middle", extra='transform="rotate(-90 15 121)"'))
    lines.append(text(WIDTH / 2, 248, "Implemented ordered waits (normal path)", 9, "middle"))
    for x, shape, label in ((64, "workflow", "Sequential / path / queue"),
                            (248, "reactive", "Reactive control"),
                            (390, "other", "Interlock / PID")):
        lines.append(marker(x, 266, shape, 3.4))
        lines.append(text(x + 10, 269, label, 9))
    lines.append(text(WIDTH / 2, 282, "Negative Δ = lower coroutine score; clang-tidy, macros ignored", 9, "middle"))
    return "\n".join(lines + ["</svg>"])


def main():
    categories, waits, values = load()
    OUT.mkdir(parents=True, exist_ok=True)
    figures = {"fig_waits_vs_cognitive_change": waits_figure(categories, waits, values)}
    for stem, svg in figures.items():
        source = OUT / (stem + ".svg")
        source.write_text(svg, encoding="utf-8")
        print("Wrote", source.name)


if __name__ == "__main__":
    main()
