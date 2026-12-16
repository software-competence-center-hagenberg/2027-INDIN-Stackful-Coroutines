#!/usr/bin/env python3
"""Generate compile commands for both example variants."""

import json
import os
import shutil

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
EXAMPLES = os.path.join(ROOT, "examples")
COMMON = os.path.join(ROOT, "common")
THIRD_PARTY_SP = os.path.join(ROOT, "third_party", "sp_coroutine")

compiler = shutil.which("clang") or shutil.which("cc") or "clang"
include_args = ["-I", COMMON, "-I", THIRD_PARTY_SP, "-I", EXAMPLES]

commands = []
for directory, dirs, files in os.walk(EXAMPLES):
    dirs[:] = [name for name in dirs if name != "cr_old"]
    for filename in files:
        if not filename.endswith(".c"):
            continue
        path = os.path.join(directory, filename)
        args = [compiler, "-std=c11", *include_args]
        if filename.endswith("_cr.c"):
            args.append("-DUSE_COROUTINE")
        args += ["-c", path]
        commands.append({"directory": ROOT, "arguments": args, "file": path})

output = os.path.join(ROOT, "compile_commands.json")
with open(output, "w", encoding="utf-8") as handle:
    json.dump(commands, handle, indent=2)
print(f"Wrote {len(commands)} entries to {output}")
