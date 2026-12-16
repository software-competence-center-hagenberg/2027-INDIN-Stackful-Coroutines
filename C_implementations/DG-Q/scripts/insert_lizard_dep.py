#!/usr/bin/env python3
import sys

p = r"C:\git\PLC_Examples-repro_v2\scripts\run_metrics.ps1"
with open(p, encoding='utf-8') as f:
    lines = f.readlines()

lizard_lines = [
    "\n",
    "$Lizard = Get-Exe 'lizard'\n",
    "if ($Lizard) {\n",
    "    Write-Host \"  lizard:     $Lizard\"\n",
    "} else {\n",
    "    Fail \"lizard not found — install with: pip install lizard (then open a NEW shell)\"\n",
    "}\n",
]

for i, line in enumerate(lines):
    if line.strip().startswith("$Lizard"):
        print("lizard dependency already present")
        sys.exit(0)

# Insert after the clang-tidy block (line index 94, which is the else for Fail)
insert_at = 95
lines = lines[:insert_at] + lizard_lines + lines[insert_at:]

with open(p, 'w', encoding='utf-8', newline="") as f:
    f.writelines(lines)
print('Inserted lizard dependency check')
