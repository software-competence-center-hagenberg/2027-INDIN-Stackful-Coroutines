#!/usr/bin/env python3
"""
compare_variants.py — Per-case comparison of step-chain vs coroutine metrics.

Reads the two per-variant metric CSVs produced by run_metrics.ps1:
    csv/stepchain_metrics.csv
    csv/coroutine_metrics.csv

plus the clang-tidy cognitive summary produced by clang_tidy_cognitive.py:
    csv/cognitive_summary.csv

and writes a merged comparison CSV:
    csv/comparison.csv

The first column is 'repo' (the repository / workspace directory name), so
comparison CSVs of several repositories can be concatenated into one dataset.
Override it with --repo NAME (e.g. when a checkout lives in a renamed folder).

For every numeric metric the output contains the stepchain value, the
coroutine value, the absolute delta (coro - step) and the relative change
(delta as a percentage of the stepchain value).

A positive delta means the coroutine variant is "larger" (more code,
higher complexity, ...) than the step-chain variant; a negative delta
means the coroutine variant is smaller / less complex.

Usage:
    python E_metrics/measurement_scripts/compare_variants.py [--csv-dir DIR] [--out FILE]

Defaults to E_metrics/raw_metrics/IG-Q. With --csv-dir, comparison.csv is
written into that input directory unless --out explicitly selects another file.
"""

import csv
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CSV_DIR = os.path.join(ROOT, "raw_metrics", "IG-Q")

STEP_FILE = "stepchain_metrics.csv"
CORO_FILE = "coroutine_metrics.csv"
COG_FILE = "cognitive_summary.csv"
OUT_FILE = "comparison.csv"

# Metrics that are numeric and therefore comparable.
# The prefix of each name identifies the tool that produced it:
#   scc_*     -> scc            (LOC, cyclomatic complexity)
#   lizard_*  -> lizard         (cyclomatic complexity)
#   custom_*  -> custom counters inside metrics.py
#   clangtidy_* -> clang-tidy   (see COG_COLUMNS)
# "file" is the join key (via case/name) and is not compared.
METRICS = [
    "scc_code",
    "scc_blank",
    "scc_comment",
    "scc_lines",
    "scc_complexity",
    "lizard_cyclo",
    "custom_cognitive",
    "custom_functions",
    "custom_states",
]

# Columns taken verbatim from cognitive_summary.csv (clang-tidy
# readability-function-cognitive-complexity). The delta_* columns of that
# file are NOT copied; deltas are recomputed here like for every other metric.
COG_COLUMNS = [
    "clangtidy_step_total",
    "clangtidy_coro_total",
    "clangtidy_step_top_func",
    "clangtidy_step_top_score",
    "clangtidy_coro_top_func",
    "clangtidy_coro_top_score",
    "clangtidy_step_func_count",
    "clangtidy_coro_func_count",
    "clangtidy_step_total_nomacro",
    "clangtidy_coro_total_nomacro",
    "clangtidy_delta_nomacro",
    "clangtidy_delta_pct_nomacro",
]

# ── helpers ──────────────────────────────────────────────────────────────────

def read_metrics(path: str) -> dict[str, dict[str, str]]:
    """Read a metrics CSV and return {case-number: row-dict}.

    The key is the zero-padded case number taken from the file name
    (e.g. 'examples/case01_conveyor_cr.c' -> '01'), which is identical
    for both variants.
    """
    rows: dict[str, dict[str, str]] = {}
    if not os.path.isfile(path):
        return rows
    with open(path, newline="", encoding="utf-8-sig") as fh:
        reader = csv.DictReader(fh)
        for row in reader:
            fname = (row.get("file") or "").strip()
            if not fname:
                continue
            base = os.path.splitext(os.path.basename(fname))[0]
            # strip trailing '_cr' and everything after the case number
            head, _, _ = base.partition("_")
            if not head.startswith("case") or not head[4:].isdigit():
                continue
            # normalise the zero-padded case number: "01" -> "1"
            rows[str(int(head[4:]))] = row
    return rows


def read_cognitive_summary(path: str) -> dict[str, dict[str, str]]:
    """Read cognitive_summary.csv and return {case-number: row-dict}.

    The case number in this file is not zero-padded, so it is normalised
    to a plain integer string to match the keys of read_metrics().
    """
    rows: dict[str, dict[str, str]] = {}
    if not os.path.isfile(path):
        return rows
    with open(path, newline="", encoding="utf-8-sig") as fh:
        reader = csv.DictReader(fh)
        for row in reader:
            raw = (row.get("case") or "").strip()
            if not raw.isdigit():
                continue
            rows[str(int(raw))] = row
    return rows


def to_int(value: str) -> int | None:
    try:
        return int(str(value).strip())
    except (TypeError, ValueError):
        return None


def fmt(value) -> str:
    return "" if value is None else str(value)


# ── main logic ───────────────────────────────────────────────────────────────

def resolve_repo_name(csv_dir: str) -> str:
    """Derive the repository name from the workspace directory.

    Falls back to the current working directory when the CSV directory is
    not located inside a 'csv' folder.
    """
    abs_dir = os.path.abspath(csv_dir)
    parent, leaf = os.path.split(abs_dir)
    return (os.path.basename(parent) if leaf.lower() == "csv" else leaf) or "unknown"


def build_comparison(step_rows: dict, coro_rows: dict,
                     cog_rows: dict, repo: str = "") -> list[dict]:
    """Merge step/coroutine rows per case and compute deltas."""
    all_cases = sorted(set(step_rows) | set(coro_rows) | set(cog_rows))
    result: list[dict] = []

    for case in all_cases:
        s = step_rows.get(case)
        c = coro_rows.get(case)
        g = cog_rows.get(case)
        # derive the case name from the file name:
        # "examples/case01_conveyor_cr.c" -> "conveyor"
        src = (s or {}).get("file") or (c or {}).get("file") or ""
        base = os.path.splitext(os.path.basename(src.strip()))[0]
        _head, sep, tail = base.partition("_")
        name = tail if sep else base
        name = name.removesuffix("_cr")
        if not name:
            # fall back to the name column of cognitive_summary.csv
            name = (g or {}).get("name", "")

        out: dict[str, str] = {
            "repo": repo,
            "case": case,
            "name": name,
            "step_file": fmt((s or {}).get("file")),
            "coro_file": fmt((c or {}).get("file")),
            "step_present": "1" if s else "0",
            "coro_present": "1" if c else "0",
            "cognitive_present": "1" if g else "0",
        }
        for metric in METRICS:
            sv = to_int(s.get(metric)) if s else None
            cv = to_int(c.get(metric)) if c else None
            out[f"step_{metric}"] = fmt(sv)
            out[f"coro_{metric}"] = fmt(cv)
            if sv is None or cv is None:
                out[f"delta_{metric}"] = ""
                out[f"delta_pct_{metric}"] = ""
            else:
                d = cv - sv
                out[f"delta_{metric}"] = str(d)
                if sv == 0:
                    # percentage undefined when the stepchain value is 0
                    out[f"delta_pct_{metric}"] = "" if d != 0 else "0.0"
                else:
                    out[f"delta_pct_{metric}"] = f"{100.0 * d / sv:.1f}"

        # clang-tidy cognitive summary columns (copied verbatim, except the
        # delta columns which are recomputed here)
        for col in COG_COLUMNS:
            out[f"cog_{col}"] = fmt((g or {}).get(col))
        sv = to_int(g.get("clangtidy_step_total")) if g else None
        cv = to_int(g.get("clangtidy_coro_total")) if g else None
        if sv is None or cv is None:
            out["cog_delta_total"] = ""
            out["cog_delta_pct_total"] = ""
        else:
            d = cv - sv
            out["cog_delta_total"] = str(d)
            out["cog_delta_pct_total"] = "" if sv == 0 else f"{100.0 * d / sv:.1f}"
        result.append(out)
    return result


def write_csv(path: str, rows: list[dict]) -> None:
    header = ["repo", "case", "name", "step_file", "coro_file", "step_present",
              "coro_present", "cognitive_present"]
    for metric in METRICS:
        header += [f"step_{metric}", f"coro_{metric}",
                   f"delta_{metric}", f"delta_pct_{metric}"]
    for col in COG_COLUMNS:
        header.append(f"cog_{col}")
    header += ["cog_delta_total", "cog_delta_pct_total"]
    os.makedirs(os.path.dirname(os.path.abspath(path)), exist_ok=True)
    with open(path, "w", newline="", encoding="utf-8") as fh:
        writer = csv.DictWriter(fh, fieldnames=header)
        writer.writeheader()
        writer.writerows(rows)


def main(argv: list[str]) -> int:
    csv_dir = CSV_DIR
    out_path = None
    repo = None

    args = list(argv)
    while args:
        arg = args.pop(0)
        if arg == "--csv-dir" and args:
            csv_dir = args.pop(0)
        elif arg == "--repo" and args:
            repo = args.pop(0)
        elif arg == "--out" and args:
            out_path = args.pop(0)
        elif arg in ("-h", "--help"):
            print(__doc__)
            return 0
        else:
            print(f"unknown argument: {arg}", file=sys.stderr)
            return 2

    out_path = out_path if out_path is not None else os.path.join(csv_dir, OUT_FILE)
    repo = repo if repo is not None else resolve_repo_name(csv_dir)
    step_csv = os.path.join(csv_dir, STEP_FILE)
    coro_csv = os.path.join(csv_dir, CORO_FILE)
    cog_csv = os.path.join(csv_dir, COG_FILE)

    step_rows = read_metrics(step_csv)
    coro_rows = read_metrics(coro_csv)
    cog_rows = read_cognitive_summary(cog_csv)

    if not step_rows and not coro_rows:
        print(f"ERROR: no data found in {step_csv!r} / {coro_csv!r}\n"
              f"Run 'scripts/run_metrics.ps1' first.", file=sys.stderr)
        return 1

    rows = build_comparison(step_rows, coro_rows, cog_rows, repo)
    write_csv(out_path, rows)

    n_step = len(step_rows)
    n_coro = len(coro_rows)
    n_cog = len(cog_rows)
    n_both = sum(1 for r in rows if r["step_present"] and r["coro_present"])
    print(f"comparison written to {out_path}")
    print(f"  stepchain rows: {n_step}")
    print(f"  coroutine rows: {n_coro}")
    print(f"  cognitive rows: {n_cog}")
    print(f"  cases with both variants: {n_both}")
    only_step = sorted(set(step_rows) - set(coro_rows))
    only_coro = sorted(set(coro_rows) - set(step_rows))
    if only_step:
        print(f"  WARN cases missing coroutine variant: {', '.join(only_step)}")
    if only_coro:
        print(f"  WARN cases missing stepchain variant: {', '.join(only_coro)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))

