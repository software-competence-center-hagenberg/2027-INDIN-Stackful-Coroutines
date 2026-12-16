#!/usr/bin/env python3
"""
clang_tidy_cognitive.py — Per-case cognitive complexity comparison (clang-tidy).

Uses clang-tidy's `readability-function-cognitive-complexity` check to measure
and compare cognitive complexity between step-chain and coroutine variants.
(The paper's custom SonarQube-style scorer lives in custom_cognitive.py.)

Usage:
    python E_metrics/scoring_algorithm/clang_tidy_cognitive.py [--root DIR] [--clang-tidy PATH]

Defaults to C_implementations/IG-Q. --examples-dir overrides <root>/examples;
--csv overrides the output directory <root>/csv.

Requires: clang-tidy on PATH.
"""

import argparse
import csv
import json
import os
import re
import shutil
import subprocess
import sys

ROOT = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))),
                    'C_implementations', 'IG-Q')
EXAMPLES = os.path.join(ROOT, "examples")
CSV_DIR = os.path.join(ROOT, "csv")
CORO_SUFFIX = '_cr'


# ── helpers ──────────────────────────────────────────────────────────────────

def find_clang_tidy() -> str | None:
    """Locate the clang-tidy executable."""
    candidates: list[str] = [
        r"C:\Program Files\LLVM\bin\clang-tidy.exe",
    ]
    on_path = shutil.which("clang-tidy")
    if on_path:
        candidates.append(on_path)
    for cand in candidates:
        try:
            r = subprocess.run(
                [cand, "--version"],
                capture_output=True, text=True, timeout=10,
            )
            if r.returncode == 0:
                return cand
        except (OSError, FileNotFoundError, subprocess.TimeoutExpired):
            continue
    return None


def discover_cases() -> list[tuple[int, str, str, str]]:
    """Return sorted list of (case_num, name, step_path, coro_path)."""
    pattern = re.compile(r"^case(\d+)_([a-z_]+)(?:_cr)?\.c$")
    cases: dict[int, dict] = {}

    for fname in os.listdir(EXAMPLES):
        m = pattern.match(fname)
        if not m:
            continue
        num = int(m.group(1))
        name = m.group(2)
        fpath = os.path.join(EXAMPLES, fname)

        if fname.endswith(CORO_SUFFIX + ".c"):
            # coroutine variant
            cases.setdefault(num, {})["coro"] = fpath
            if CORO_SUFFIX + ".c" in fname:
                base_name = fname[: -len(CORO_SUFFIX + ".c")]
                m2 = pattern.match(base_name + ".c")
                if m2:
                    name = m2.group(2)
        else:
            # step-chain variant
            cases.setdefault(num, {})["step"] = fpath

    result = []
    for num in sorted(cases):
        info = cases[num]
        step = info.get("step")
        coro = info.get("coro")
        if step and coro:
            # Derive case name from the step-chain file
            base = os.path.basename(step)
            name_match = re.match(r"case\d+_(.+)\.c", base)
            name = name_match.group(1) if name_match else base
            result.append((num, name, step, coro))
    return result


def run_clang_tidy(tidy_path: str, filepath: str,
                   ignore_macros: bool = False) -> list[tuple[str, int]]:
    """Run clang-tidy cognitive complexity on a file.

    Runs readability-function-cognitive-complexity with threshold 0.
    When ignore_macros is False (default), macro expansions are counted
    towards the score; when True, the IgnoreMacros option is enabled so
    that complexity inside macro expansions is ignored.

    Returns list of (function_name, score) for functions with score > 0
    defined in the source file itself (excludes header inlines like cr_setup).
    """
    rel_file = os.path.relpath(filepath, ROOT)

    config = {
        "Checks": "-*,readability-function-cognitive-complexity",
        "CheckOptions": {
            "readability-function-cognitive-complexity.Threshold": "0",
            "readability-function-cognitive-complexity.IgnoreMacros": str(ignore_macros).lower(),
        },
    }

    # Use --p= to pick up compile_commands.json from ROOT
    cmd = [
        tidy_path,
        "--p=" + ROOT,
        "--config=" + json.dumps(config),
        filepath,
    ]

    result = subprocess.run(cmd, capture_output=True, text=True, timeout=30)
    output = result.stdout + result.stderr
    if result.returncode or re.search(r"\b(?:fatal )?error:", output):
        raise RuntimeError(f"clang-tidy failed for {filepath} (exit {result.returncode}):\n{output}")

    functions: list[tuple[str, int]] = []
    for line in output.split("\n"):
        # Match: path:N:M: warning: function 'name' has cognitive complexity of N
        # The path may contain spaces (e.g. "Coroutine Paper"), so anchor on
        # the ":N:M: warning:" marker rather than assuming a space-free path.
        m = re.search(
            r"^(.*?):(\d+):(\d+):\s+warning:\s+function\s+'([^']+?)'\s+"
            r"has cognitive complexity of (\d+)",
            line,
        )
        if m:
            file_in_warning = m.group(1)
            func_name = m.group(4)
            score = int(m.group(5))
            # Only count functions defined in the source file itself,
            # not inline functions from headers (cr_setup, cr_inst, etc.).
            # clang-tidy may report the file as an absolute path or as a
            # path relative to the compile-dir (the latter happens when the
            # absolute path contains spaces), so compare by normalised
            # basename as well as full path.
            same_full = os.path.normpath(file_in_warning) == os.path.normpath(filepath)
            same_base = os.path.basename(os.path.normpath(file_in_warning)) == os.path.basename(os.path.normpath(filepath))
            if same_full or same_base:
                functions.append((func_name, score))

    return functions


# ── main ─────────────────────────────────────────────────────────────────────

def write_csv(rows: list[dict], out_dir: str) -> None:
    """Write two CSV files under out_dir:
    - cognitive_summary.csv : one row per case (step/coro totals, delta, top func)
    - cognitive_functions.csv : long format, one row per function per variant, all cases
    """
    os.makedirs(out_dir, exist_ok=True)

    summary_path = os.path.join(out_dir, "cognitive_summary.csv")
    with open(summary_path, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["case", "name",
                    "clangtidy_step_total", "clangtidy_coro_total",
                    "clangtidy_delta", "clangtidy_delta_pct",
                    "clangtidy_step_top_func", "clangtidy_step_top_score",
                    "clangtidy_coro_top_func", "clangtidy_coro_top_score",
                    "clangtidy_step_func_count", "clangtidy_coro_func_count",
                    "clangtidy_step_total_nomacro", "clangtidy_coro_total_nomacro",
                    "clangtidy_delta_nomacro", "clangtidy_delta_pct_nomacro"])
        for r in rows:
            w.writerow([
                r["case"], r["name"], r["step_total"], r["coro_total"],
                r["delta"], f"{r['delta_pct']:.1f}",
                r["step_top_name"], r["step_top"],
                r["coro_top_name"], r["coro_top"],
                r["step_funcs"], r["coro_funcs"],
                r["step_total_nm"], r["coro_total_nm"],
                r["delta_nm"], f"{r['delta_pct_nm']:.1f}",
            ])

    funcs_path = os.path.join(out_dir, "cognitive_functions.csv")
    with open(funcs_path, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["case", "name", "variant", "function", "score"])
        for r in rows:
            for fname, score in r["step_funcs_detail"]:
                w.writerow([r["case"], r["name"], "step", fname, score])
            for fname, score in r["coro_funcs_detail"]:
                w.writerow([r["case"], r["name"], "coro", fname, score])

    print(f"CSV written: {summary_path}", file=sys.stderr)
    print(f"CSV written: {funcs_path}", file=sys.stderr)


def main():
    global ROOT, EXAMPLES, CORO_SUFFIX
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', default=ROOT)
    parser.add_argument('--examples-dir')
    parser.add_argument('--coro-suffix', default='_cr')
    parser.add_argument('--clang-tidy')
    parser.add_argument('--csv')
    args = parser.parse_args()
    ROOT = os.path.abspath(args.root)
    EXAMPLES = os.path.abspath(args.examples_dir) if args.examples_dir else os.path.join(ROOT, 'examples')
    CORO_SUFFIX = args.coro_suffix
    tidy_path = args.clang_tidy
    csv_dir = args.csv if args.csv is not None else os.path.join(ROOT, 'csv')

    if not tidy_path:
        tidy_path = find_clang_tidy()
    if not tidy_path:
        print(
            "Error: clang-tidy not found.\n"
            "  Specify with --clang-tidy PATH",
            file=sys.stderr,
        )
        sys.exit(1)

    # Verify
    r = subprocess.run([tidy_path, "--version"], capture_output=True, text=True)
    if r.returncode != 0:
        print(f"Error: {tidy_path} --version failed", file=sys.stderr)
        sys.exit(1)

    version = r.stdout.strip()

    cases = discover_cases()
    if not cases:
        print("No case pairs found in examples/", file=sys.stderr)
        sys.exit(1)

    # Analyze each case pair
    rows = []
    for num, name, step_path, coro_path in cases:
        step_funcs = run_clang_tidy(tidy_path, step_path, False)
        coro_funcs = run_clang_tidy(tidy_path, coro_path, False)
        step_funcs_nm = run_clang_tidy(tidy_path, step_path, True)
        coro_funcs_nm = run_clang_tidy(tidy_path, coro_path, True)

        step_total = sum(s for _, s in step_funcs)
        coro_total = sum(s for _, s in coro_funcs)
        step_total_nm = sum(s for _, s in step_funcs_nm)
        coro_total_nm = sum(s for _, s in coro_funcs_nm)

        # Top function per variant
        step_top = max(step_funcs, key=lambda x: x[1])[1] if step_funcs else 0
        coro_top = max(coro_funcs, key=lambda x: x[1])[1] if coro_funcs else 0

        step_max_name = max(step_funcs, key=lambda x: x[1])[0] if step_funcs else "-"
        coro_max_name = max(coro_funcs, key=lambda x: x[1])[0] if coro_funcs else "-"


        delta = coro_total - step_total
        delta_pct = (delta / step_total * 100) if step_total > 0 else 0
        delta_nm = coro_total_nm - step_total_nm
        delta_pct_nm = (delta_nm / step_total_nm * 100) if step_total_nm > 0 else 0

        rows.append({
            "case": num,
            "name": name,
            "step_total": step_total,
            "coro_total": coro_total,
            "step_total_nm": step_total_nm,
            "coro_total_nm": coro_total_nm,
            "delta_nm": delta_nm,
            "delta_pct_nm": delta_pct_nm,
            "step_top": step_top,
            "coro_top": coro_top,
            "step_top_name": step_max_name,
            "coro_top_name": coro_max_name,
            "step_funcs": len(step_funcs),
            "coro_funcs": len(coro_funcs),
            "delta": delta,
            "delta_pct": delta_pct,
            "step_funcs_detail": sorted(step_funcs, key=lambda x: -x[1]),
            "coro_funcs_detail": sorted(coro_funcs, key=lambda x: -x[1]),
        })

    if csv_dir:
        write_csv(rows, csv_dir)

    # ── summary table ──────────────────────────────────────────────────
    step_sum = sum(r["step_total"] for r in rows)
    coro_sum = sum(r["coro_total"] for r in rows)
    overall_delta = coro_sum - step_sum
    overall_pct = (overall_delta / step_sum * 100) if step_sum > 0 else 0

    print(f"clang-tidy: {version}")
    print(f"Cases analyzed: {len(rows)}")
    print()

    headers = ["Case", "Name", "Step", "Coro", "Delta", "Delta%", "Step-Top Func", "Coro-Top Func"]
    keys = ["case", "name", "step_total", "coro_total", "delta", "delta_pct",
            "step_top_name", "coro_top_name"]
    # Format delta_pct as string
    for r in rows:
        r["delta_pct_str"] = f"{r['delta_pct']:+.1f}%"

    col_w = [len(h) for h in headers]
    display_keys = ["case", "name", "step_total", "coro_total", "delta",
                    "delta_pct_str", "step_top_name", "coro_top_name"]
    for r in rows:
        for i, k in enumerate(display_keys):
            col_w[i] = max(col_w[i], len(str(r[k])))
    # Total row width
    total_label = f"Total ({len(rows)} cases)"
    col_w[1] = max(col_w[1], len(total_label))

    pad = 2
    fmt = "".join(f"{{:<{w + pad}}}" for w in col_w)

    sep = "".join("-" * (w + pad) for w in col_w)

    print(sep)
    print(fmt.format(*headers))
    print(sep)
    for r in rows:
        print(fmt.format(*[str(r[k]) for k in display_keys]))
    print(sep)

    total_delta_str = f"+{overall_delta}" if overall_delta >= 0 else str(overall_delta)
    total_pct_str = f"+{overall_pct:.1f}%" if overall_pct >= 0 else f"{overall_pct:.1f}%"
    print(fmt.format("", total_label, step_sum, coro_sum, total_delta_str,
                     total_pct_str, "", ""))
    print()

    # ── per-function detail for top-3 cases by delta ───────────────────
    print("=" * 80)
    print("DETAILED FUNCTION BREAKDOWN - Top 5 Cases by Complexity Difference")
    print("=" * 80)

    top5 = sorted(rows, key=lambda r: -r["delta"])[:5]
    for r in top5:
        print()
        d = f"+{r['delta']}" if r['delta'] >= 0 else str(r['delta'])
        p = f"+{r['delta_pct']:.1f}%" if r['delta_pct'] >= 0 else f"{r['delta_pct']:.1f}%"
        print(f"Case {r['case']} ({r['name']}) - Step: {r['step_total']}, "
        f"Coro: {r['coro_total']}, Delta: {d} ({p})")
        print()

        print("  Step-Chain functions (per-function clang-tidy cognitive complexity):")
        for fname, score in r["step_funcs_detail"]:
            print(f"    {score:>4}  {fname}")
        print()
        print(f"  Step-Chain clang-tidy cognitive total: {r['step_total']}")

        print("  Coroutine functions (per-function clang-tidy cognitive complexity):")
        for fname, score in r["coro_funcs_detail"]:
            print(f"    {score:>4}  {fname}")
        print()
        print(f"  Coroutine clang-tidy cognitive total: {r['coro_total']}")
        print()
        print("-" * 80)


if __name__ == "__main__":
    main()

