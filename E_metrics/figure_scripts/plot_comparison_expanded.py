#!/usr/bin/env python3
"""Generate the named-case heatmap with relative and absolute panels, as SVG/PDF.

Shares data, ordering and colors with the paper's compact heatmap.
Run directly or via plot_comparison.py; PDF export requires Inkscape.
"""

import math

from plot_comparison_compact import (
    BLUE_END, BLUE_START, GROUPS, METRICS, REPOS, REPO_LABELS,
    blend, color, load_data, rect, save_figure, signed, text,
)


def main():
    records, waits, categories, subgroup_order = load_data()
    # Generous dimensions keep full case names and all 75 implementation rows readable.
    width, top, row_h = 1600, 130, 23
    bottom = top + len(categories) * len(REPOS) * row_h
    height = bottom + 150
    case_x, variant_x, wait_x = 64, 385, 445
    wait_w, cell_w, relative_x, gap = 48, 120, 515, 48
    absolute_x = relative_x + len(METRICS) * cell_w + gap
    svg = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" '
           f'viewBox="0 0 {width} {height}">',
           '<title>Relative and absolute complexity changes by case and implementation</title>',
           '<desc>The same cases, groups and metrics as the compact heatmap, with full '
           'case names and separate percentage and score-change panels.</desc>',
           rect(0, 0, width, height, "white"), '<g font-family="Arial, sans-serif">',
           text(width / 2, 27, "Coroutine minus step-chain complexity", 22),
           text(relative_x + 2 * cell_w, 65, "Relative change (%)", 18),
           text(absolute_x + 2 * cell_w, 65, "Absolute score change", 18),
           text(case_x, 106, "Case", 14, "start"),
           text(variant_x, 106, "Variant", 14), text(wait_x + wait_w / 2, 106, "Waits", 14)]
    headers = ("SCC|cyclomatic", "Lizard|cyclomatic", "Custom|cognitive", "clang-tidy|cognitive")
    for left in (relative_x, absolute_x):
        for j, header in enumerate(headers):
            for line, label in enumerate(header.split("|")):
                svg.append(text(left + (j + .5) * cell_w, 96 + line * 17, label, 14))

    def changes(row):
        result = []
        for metric in METRICS:
            step_key = "cog_clangtidy_step_total_nomacro" if metric == "clangtidy" else f"step_{metric}"
            coro_key = "cog_clangtidy_coro_total_nomacro" if metric == "clangtidy" else f"coro_{metric}"
            step, coro = float(row[step_key]), float(row[coro_key])
            if not math.isfinite(step) or not math.isfinite(coro):
                raise ValueError("Invalid metric value")
            delta = coro - step
            result.append((100 * delta / step if step else math.nan, delta))
        return result

    values = {(repo, case): changes(records[repo, case]) for _, case in categories for repo in REPOS}
    limits = [max(1, max(abs(row[j][1]) for row in values.values())) for j in range(len(METRICS))]
    max_wait = max(int(waits[case][repo]) for _, case in categories for repo in REPOS)
    group_start = 0
    for group, _, count in GROUPS:
        center = top + (group_start + count / 2) * len(REPOS) * row_h
        svg.append(text(17, center, f"{group.capitalize()} (n = {count})", 15,
                        extra=f'transform="rotate(-90 17 {center})"'))
        group_start += count
    for k, (category, case) in enumerate(categories):
        y_case = top + k * len(REPOS) * row_h
        if k == 0 or category != categories[k - 1][0]:
            end = k + 1
            while end < len(categories) and categories[end][0] == category:
                end += 1
            center = top + (k + end) / 2 * len(REPOS) * row_h
            label = "PID" if category == "pid" else category.capitalize()
            svg.append(text(43, center, label, 14, extra=f'transform="rotate(-90 43 {center})"'))
        names = {records[repo, case]["name"] for repo in REPOS}
        if len(names) != 1:
            raise ValueError(f"Inconsistent case name: {case}")
        name = names.pop().replace("_", " ")
        svg.append(text(case_x, y_case + 1.5 * row_h, f"{case:02d}  {name}", 15, "start"))
        for ri, repo in enumerate(REPOS):
            y = y_case + ri * row_h
            svg.append(text(variant_x, y + row_h / 2, REPO_LABELS[repo], 14))
            count = int(waits[case][repo])
            fraction = (count - 1) / (max_wait - 1) if count and max_wait > 1 else 0
            svg.extend((rect(wait_x, y, wait_w, row_h, blend(BLUE_START, BLUE_END, fraction) if count else "white"),
                        text(wait_x + wait_w / 2, y + row_h / 2, count, 14)))
            for j, (percent, delta) in enumerate(values[repo, case]):
                # Absolute shades are normalized per metric; printed scores remain unscaled.
                absolute_color = color(math.copysign(1 + 99 * (abs(delta) - 1) / max(1, limits[j] - 1), delta)) if delta else color(0)
                for left, fill, label in (
                    (relative_x, color(percent), signed(percent) + "%" if math.isfinite(percent) else "n/a"),
                    (absolute_x, absolute_color, signed(delta)),
                ):
                    x = left + j * cell_w
                    svg.extend((rect(x, y, cell_w, row_h, fill), text(x + cell_w / 2, y + row_h / 2, label, 14)))
        group_boundary = k == 0 or subgroup_order[category][0] != subgroup_order[categories[k - 1][0]][0]
        category_boundary = k == 0 or category != categories[k - 1][0]
        line_left = 4 if group_boundary else 30 if category_boundary else 60
        stroke_width = 1.8 if group_boundary else 1.2 if category_boundary else .5
        svg.append(f'<path d="M{line_left} {y_case}H{absolute_x + 4 * cell_w}" stroke="#444" stroke-width="{stroke_width}"/>')
    svg.append(f'<path d="M4 {bottom}H{absolute_x + 4 * cell_w}" stroke="#444"/>')
    for i in range(-100, 101):
        svg.append(rect(relative_x + (i + 100) * 2, bottom + 25, 2, 12, color(i)))
    for i in (-100, 0, 100):
        svg.append(text(relative_x + (i + 100) * 2, bottom + 54, f"{i:+d}%" if i else "0", 13))
    svg.extend((text(absolute_x, bottom + 35, "Absolute colors scaled within each metric column.", 14, "start"),
                text(case_x, bottom + 82, "Negative favors coroutines; zero is white; positive is yellow to red. Relative colors capped at ±100%.", 14, "start"),
                text(case_x, bottom + 106, "clang-tidy ignores macros. Gray / n/a: zero baseline. Waits: implemented normal path; excludes triggers, scan yields and faults.", 14, "start"),
                '</g></svg>'))
    save_figure("comparison_heatmap_expanded", "\n".join(svg))


if __name__ == "__main__":
    main()
