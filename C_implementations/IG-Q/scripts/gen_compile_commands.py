#!/usr/bin/env python3
"""Generate a minimal compile_commands.json for the PLC Examples project."""

import json
import os

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXAMPLES = os.path.join(ROOT, "examples")
COMMON = os.path.join(ROOT, "common")
THIRD_PARTY_SP = os.path.join(ROOT, "third_party", "sp_coroutine")

# Quote every path: the repository path contains spaces ("Coroutine Paper"),
# and clang-tidy splits the "command" string on unescaped spaces.
include_flags = " ".join([
    '-I"' + COMMON + '"',
    '-I"' + THIRD_PARTY_SP + '"',
    '-I"' + EXAMPLES + '"',
])

commands = []
for d, dirs, files in os.walk(EXAMPLES):
    if "cr_old" in d:
        continue
    for f in files:
        if f.endswith(".c"):
            fpath = os.path.join(d, f).replace("\\", "/")
            variant_flags = ' -DUSE_COROUTINE' if f.endswith('_cr.c') else ''
            cmd = 'cc ' + include_flags + variant_flags + ' -c "' + fpath + '"'
            commands.append({
                "directory": ROOT.replace("\\", "/"),
                "command": cmd,
                "file": fpath,
            })

out = os.path.join(ROOT, "compile_commands.json")
with open(out, "w") as fh:
    json.dump(commands, fh, indent=2)
print(f"Wrote {len(commands)} entries to {out}")
