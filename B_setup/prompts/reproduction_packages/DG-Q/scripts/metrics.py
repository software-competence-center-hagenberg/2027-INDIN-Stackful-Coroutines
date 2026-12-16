#!/usr/bin/env python3
"""
metrics.py — Combined code metrics for PLC Examples.

Runs scc for LOC / cyclomatic complexity, then adds custom counters for
functions and explicit FSM states.

Usage:
    python scripts/metrics.py <file1> [file2 ...]

Requires: scc (https://github.com/boyter/scc) available on PATH.
"""

import csv
import json
import os
import re
import shutil
import subprocess
import sys

# ── helpers ──────────────────────────────────────────────────────────────────

def find_scc() -> str | None:
    """Locate the scc executable."""
    # Try PATH first (works after a fresh shell when winget installed)
    scc = shutil.which("scc")
    if scc:
        return scc
    # Winget install location (hard-coded fallback)
    local = os.environ.get("LOCALAPPDATA", r"C:\Users\walchshofer\AppData\Local")
    candidate = os.path.join(
        local,
        r"Microsoft\WinGet\Packages\BenBoyter.scc_Microsoft.Winget.Source_8wekyb3d8bbwe\scc.exe",
    )
    if os.path.isfile(candidate):
        return candidate
    return None


def find_lizard() -> str | None:
    """Locate the python executable used to run lizard as `python -m lizard`."""
    return shutil.which("python") or "python"


def count_functions(text: str) -> int:
    """Count C function definitions.

    Strategy: find ``type name(`` then walk parens to find the matching `)`
    and check for a following `{`.
    """
    count = 0
    for m in re.finditer(
        r"""^\s*(?!(?:if|else|while|for|switch|do|return|sizeof|typedef|struct|enum|union)\b)[a-zA-Z_]\w*\s+[a-zA-Z_]\w*\s*\(""",
        text, re.MULTILINE,
    ):
        depth = 1
        i = m.end()
        while i < len(text) and depth > 0:
            ch = text[i]
            if ch == "(":
                depth += 1
            elif ch == ")":
                depth -= 1
            i += 1
        if depth != 0:
            continue
        # skip whitespace after closing paren
        while i < len(text) and text[i] in " \t\r\n":
            i += 1
        if i < len(text) and text[i] == "{":
            count += 1
    return count


def count_states(text: str) -> int:
    """Count explicit FSM states — enum entries prefixed with ``S_``."""
    return len(re.findall(r"""^\s*S[\d_]\w*""", text, re.MULTILINE))


def cognitive_complexity(text: str) -> int:
    """Calculate cognitive complexity (SonarQube-style) for C code.

    Counts branch keywords weighted by nesting depth, plus sequence
    operators (&&, ||) and ternary (?).  Replaces scc's ``--cognitive``
    which is unavailable in the installed v3.7.0.
    """
    # Strip strings and comments so keywords inside them don't count
    text = re.sub(r'"(?:[^"\\]|\\.)*"', '""', text)
    text = re.sub(r"'(?:[^'\\]|\\.)*'", "''", text)
    text = re.sub(r'//.*', '', text)
    text = re.sub(r'/\*.*?\*/', '', text, flags=re.DOTALL)

    complexity = 0
    nesting = 0

    kw_re = re.compile(
        r"\b(?:else\s+if|if|else|for|while|do|case|default|"
        r"break|continue|return|goto|switch)\b"
    )

    for line in text.split("\n"):
        stripped = line.strip()
        if not stripped:
            continue

        # Branch keywords: cost = 1 + nesting
        kw_count = len(kw_re.findall(stripped))
        complexity += kw_count * (1 + nesting)

        # Sequence operators: cost = 1 (no nesting penalty)
        complexity += stripped.count("&&") + stripped.count("||")

        # Ternary ?: cost = 1 + nesting
        ternary_count = stripped.count("?")
        complexity += ternary_count * (1 + nesting)

        # Update nesting depth
        nesting += stripped.count("{") - stripped.count("}")
        nesting = max(0, nesting)

    return complexity


def read_file(path: str) -> str | None:
    """Return file text or ``None`` on error."""
    try:
        with open(path, encoding="utf-8", errors="replace") as f:
            return f.read()
    except (FileNotFoundError, PermissionError, IsADirectoryError):
        return None


def run_scc(scc: str, files: list[str]) -> dict:
    """Return {norm_path: {code, blank, comment, lines, complexity}}."""
    cmd = [scc, "--format", "json", "--by-file"] + files
    result = subprocess.run(cmd, capture_output=True, text=True, timeout=60)
    if result.returncode != 0:
        print(f"Warning: scc stderr:\n{result.stderr}", file=sys.stderr)

    metrics: dict[str, dict] = {}
    if not result.stdout.strip():
        return metrics

    for lang_group in json.loads(result.stdout):
        for finfo in lang_group.get("Files", []):
            key = os.path.normpath(finfo["Filename"])
            metrics[key] = {
                "code": finfo.get("Code", 0),
                "blank": finfo.get("Blank", 0),
                "comment": finfo.get("Comment", 0),
                "lines": finfo.get("Lines", 0),
                "complexity": finfo.get("Complexity", 0),
            }
    return metrics


def run_lizard(python: str, files: list[str]) -> dict:
    """Run lizard per-function cyclomatic for each file.

    Invokes `python -m lizard --csv` (lizard is a pip module, not on PATH).
    CSV columns: nloc, ccount, token_count, parameter_count, length,
    function_location, file_path, function_name, signature, start_line,
    end_line.  Note: ccount here is lizard's cyclomatic complexity (CCN).

    Returns {norm_path: {lizard_cyclo: total_cyclomatic}} where
    total_cyclomatic is the sum of per-function CCN values.
    """
    cmd = [python, "-m", "lizard", "--csv"] + files
    result = subprocess.run(cmd, capture_output=True, text=True, timeout=60)
    if result.returncode != 0:
        print(f"Warning: lizard stderr:\n{result.stderr}", file=sys.stderr)
        return {}

    metrics: dict[str, dict] = {}
    if not result.stdout.strip():
        return metrics

    # Build a mapping from the file paths lizard reports back to the
    # canonical (normpath'd) input paths, so that relative paths in
    # lizard's output match the absolute/relative input paths.
    input_norms = [os.path.normpath(f) for f in files]

    reader = csv.reader(result.stdout.splitlines())
    for row in reader:
        if len(row) < 7:
            continue
        try:
            ccn = int(row[1])
        except ValueError:
            continue
        file_path = row[6]
        file_base = os.path.basename(file_path)
        # Match by basename since lizard may report relative paths
        key = None
        for inp in input_norms:
            if os.path.basename(inp) == file_base:
                key = inp
                break
        if key is None:
            key = os.path.normpath(file_path)
        entry = metrics.setdefault(key, {"lizard_cyclo": 0})
        entry["lizard_cyclo"] += ccn
    return metrics


def pair(c_path: str):
    """Return (c_file, h_file) paths given either extension."""
    if c_path.endswith(".c"):
        return c_path, c_path[:-2] + ".h"
    elif c_path.endswith(".h"):
        return c_path[:-2] + ".c", c_path
    return c_path, c_path


# ── main ─────────────────────────────────────────────────────────────────────

def write_csv(rows: list[dict], out_path: str, base: str | None = None) -> None:
    """Write the result rows as CSV (one row per file) to out_path.

    If base is given, the file column is made relative to base (forward
    slashes), so the CSV is portable across machines / repos.
    """
    fieldnames = ["file", "scc_code", "scc_blank", "scc_comment", "scc_lines",
                  "scc_complexity", "lizard_cyclo", "custom_cognitive",
                  "custom_functions", "custom_states"]

    def rel(p: str) -> str:
        p = p.replace(os.sep, "/")
        if base:
            base_n = os.path.normpath(base).replace(os.sep, "/").rstrip("/") + "/"
            if p.startswith(base_n):
                p = p[len(base_n):]
        return p

    with open(out_path, "w", newline="", encoding="utf-8") as f:
        w = csv.DictWriter(f, fieldnames=fieldnames)
        w.writeheader()
        for r in rows:
            row = {k: r[k] for k in fieldnames}
            row["file"] = rel(r["file"])
            w.writerow(row)


def main():
    # Optional leading flags: --csv OUTFILE and --base DIR (relative paths in CSV).
    csv_out = None
    base = None
    if "--csv" in sys.argv:
        i = sys.argv.index("--csv")
        if i + 1 >= len(sys.argv):
            print("Error: --csv requires an output path argument.", file=sys.stderr)
            sys.exit(1)
        csv_out = sys.argv[i + 1]
        del sys.argv[i:i + 2]
    if "--base" in sys.argv:
        i = sys.argv.index("--base")
        if i + 1 >= len(sys.argv):
            print("Error: --base requires a directory argument.", file=sys.stderr)
            sys.exit(1)
        base = sys.argv[i + 1]
        del sys.argv[i:i + 2]

    if len(sys.argv) < 2:
        print(__doc__)
        print("Metrics per file:")
        print("  SccCode    lines of actual code            (scc)")
        print("  SccBlank   blank lines                     (scc)")
        print("  SccComment comment lines                   (scc)")
        print("  SccLines   total physical lines            (scc)")
        print("  SccCyclo   cyclomatic complexity           (scc)")
        print("  CustCogn   cognitive complexity            (custom, SonarQube-style)")
        print("  CustFunc   function definitions            (custom)")
        print("  CustStates explicit FSM states (S_ enum)   (custom)")
        print()
        print("Examples:")
        print("  python scripts/metrics.py examples/case01_conveyor_belt.c")
        print("  python scripts/metrics.py examples/*.c")
        sys.exit(0)

    scc_path = find_scc()
    if not scc_path:
        print(
            "Error: scc not found on PATH.\n"
            "  Install: winget install BenBoyter.scc",
            file=sys.stderr,
        )
        sys.exit(1)

    files = sys.argv[1:]

    # One scc call for all files
    scc_data = run_scc(scc_path, files)

    # One lizard call for all files
    lizard_cyclos: dict = {}
    python_path = find_lizard()
    if python_path:
        lizard_cyclos = run_lizard(python_path, files)

    # Build result rows
    rows = []
    for fname in files:
        norm = os.path.normpath(fname)
        scc = scc_data.get(norm, {})
        c_path, h_path = pair(fname)

        funcs = 0
        states = 0
        cogn = 0
        lizard_cyclo = 0

        ct = read_file(c_path)
        if ct:
            funcs = count_functions(ct)
            cogn = cognitive_complexity(ct)

        ht = read_file(h_path)
        if ht:
            states = count_states(ht)

        # Get lizard per-function cyclomatic from the batched result
        lizard_cyclo = lizard_cyclos.get(norm, {}).get("lizard_cyclo", 0)

        rows.append(
            {
                "file": norm,
                "scc_code": scc.get("code", 0),
                "scc_blank": scc.get("blank", 0),
                "scc_comment": scc.get("comment", 0),
                "scc_lines": scc.get("lines", 0),
                "scc_complexity": scc.get("complexity", 0),
                "lizard_cyclo": lizard_cyclo,
                "custom_cognitive": cogn,
                "custom_functions": funcs,
                "custom_states": states,
            }
        )

    rows.sort(key=lambda r: r["file"])

    if csv_out:
        write_csv(rows, csv_out, base)
        print(f"CSV written to {csv_out}", file=sys.stderr)

    # ── print table ────────────────────────────────────────────────────
    headers = ["File", "SccCode", "SccBlank", "SccComment", "SccLines",
               "SccCyclo", "LizardCyclo", "CustCogn", "CustFunc", "CustStates"]
    keys = ["file", "scc_code", "scc_blank", "scc_comment", "scc_lines",
            "scc_complexity", "lizard_cyclo", "custom_cognitive",
            "custom_functions", "custom_states"]

    col_w = [len(h) for h in headers]
    for r in rows:
        for i, k in enumerate(keys):
            col_w[i] = max(col_w[i], len(str(r[k])))

    pad = 2  # min spacing between columns
    fmt = "".join(f"{{:{w + pad}}}" for w in col_w)

    sep = "".join("-" * (w + pad) for w in col_w)

    print(sep)
    print(fmt.format(*headers))
    print(sep)

    totals = [0] * len(keys)
    for r in rows:
        print(fmt.format(*[r[k] for k in keys]))
        for i, k in enumerate(keys):
            if i > 0:  # skip file column
                totals[i] += r[k]

    print(sep)
    total_label = f"Total ({len(rows)} files)"
    print(fmt.format(total_label, *[str(t) for t in totals[1:]]))


if __name__ == "__main__":
    main()

