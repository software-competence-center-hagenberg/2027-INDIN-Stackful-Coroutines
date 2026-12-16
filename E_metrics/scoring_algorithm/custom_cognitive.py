#!/usr/bin/env python3
"""
custom_cognitive.py — Custom (SonarQube-style) cognitive complexity for C code.

This is the paper's custom cognitive-complexity scorer: a source-text
heuristic that counts branch keywords weighted by nesting depth, plus
sequence operators (&&, ||) and ternary (?). No compiler is involved.

The function is imported by metrics.py, which combines it with the scc
and lizard metrics. For the clang-tidy-based cognitive complexity
(readability-function-cognitive-complexity), see clang_tidy_cognitive.py.

Usage:
    python custom_cognitive.py <file1> [file2 ...]
"""

import re
import sys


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


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(0)

    total = 0
    for path in sys.argv[1:]:
        try:
            with open(path, encoding="utf-8", errors="replace") as f:
                text = f.read()
        except OSError as e:
            print(f"Error: {e}", file=sys.stderr)
            sys.exit(1)
        score = cognitive_complexity(text)
        total += score
        print(f"{score:6d}  {path}")
    print(f"{total:6d}  Total ({len(sys.argv) - 1} files)")


if __name__ == "__main__":
    main()

