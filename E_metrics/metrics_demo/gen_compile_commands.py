#!/usr/bin/env python3
"""Generate compile_commands.json for the metrics demo (clang-tidy input).

Same shape as the benchmark projects' generator
(../measurement_scripts/gen_compile_commands.py), scoped to the two
case00 files. Run from anywhere:  python gen_compile_commands.py
"""
import json
import os

ROOT = os.path.dirname(os.path.abspath(__file__))
COMMON = os.path.join(ROOT, "common")
SP = os.path.join(ROOT, "third_party", "sp_coroutine")

include_flags = " ".join([
    '-I"' + COMMON + '"',
    '-I"' + SP + '"',
    '-I"' + ROOT + '"',
])

files = [
    ("case00_blinker.c", ""),
    ("case00_blinker_cr.c", " -DUSE_COROUTINE"),
]

commands = []
for fname, extra in files:
    fpath = os.path.join(ROOT, fname).replace("\\", "/")
    commands.append({
        "directory": ROOT.replace("\\", "/"),
        "command": "cc " + include_flags + extra + ' -c "' + fpath + '"',
        "file": fpath,
    })

out = os.path.join(ROOT, "compile_commands.json")
with open(out, "w") as fh:
    json.dump(commands, fh, indent=2)
print(f"Wrote {len(commands)} entries to {out}")
