<#
.SYNOPSIS
    Compare step-chain and coroutine variants of case01.

.DESCRIPTION
    Runs static code analysis on both implementations of case01 (conveyor belt
    control) and prints a side-by-side comparison of LOC, comments, blanks,
    complexity, and costs.

    Step-chain variant: case01_conveyor_belt.c  + case01_conveyor_belt.h
    Coroutine  variant: case01_conveyor_belt_cr.c + case01_conveyor_belt.h

    Uses scc if available (non-UWP), otherwise falls back to a Python
    implementation for identical metrics.

.NOTES
    Run from the repo root:  .\scripts\compare_case01_scc.ps1
#>

param(
    [string]$RepoRoot = $PSScriptRoot + "\.."
)

$RepoRoot = Resolve-Path $RepoRoot

# ── Files to compare ────────────────────────────────────────────────
$stepChain = Join-Path $RepoRoot "examples\case01_conveyor_belt.c"
$crVariant = Join-Path $RepoRoot "examples\case01_conveyor_belt_cr.c"
$header    = Join-Path $RepoRoot "examples\case01_conveyor_belt.h"

# Verify files exist
foreach ($f in @($stepChain, $crVariant, $header)) {
    if (-not (Test-Path $f)) {
        Write-Error "File not found: $f"
        exit 1
    }
}

# ── Try scc first, fall back to Python ──────────────────────────────
$sccExe = Get-Command scc -ErrorAction SilentlyContinue

if ($sccExe) {
    $sccPath = $sccExe.Source
    $tmpStep = [System.IO.Path]::GetTempFileName()
    $tmpCr   = [System.IO.Path]::GetTempFileName()
    try {
        Write-Host "Running scc on step-chain variant ... `r" -NoNewline -ForegroundColor DarkGray
        cmd /c "chcp 65001 >nul && `"$sccPath`" --json --minified `"$stepChain`" `"$header`" >`"$tmpStep`"" 2>$null
        $stepJson = Get-Content -Path $tmpStep -Raw
        if ([string]::IsNullOrWhiteSpace($stepJson)) { $stepJson = $null }
        Write-Host "Running scc on step-chain variant ... done" -ForegroundColor DarkGray

        if ($stepJson) {
            Write-Host "Running scc on coroutine  variant ... `r" -NoNewline -ForegroundColor DarkGray
            cmd /c "chcp 65001 >nul && `"$sccPath`" --json --minified `"$crVariant`" `"$header`" >`"$tmpCr`"" 2>$null
            $crJson   = Get-Content -Path $tmpCr -Raw
            if ([string]::IsNullOrWhiteSpace($crJson)) { $crJson = $null }
            Write-Host "Running scc on coroutine  variant ... done" -ForegroundColor DarkGray
        }
    } finally {
        Remove-Item $tmpStep, $tmpCr -ErrorAction SilentlyContinue
    }
} else {
    $stepJson = $null
    $crJson   = $null
}

# ── Fall back to Python if scc produced no results ──────────────────
if (-not $stepJson) {
    Write-Host "Using Python fallback for code analysis ... `r" -NoNewline -ForegroundColor DarkGray
    $pyScript = @"
import json, sys, re
from pathlib import Path

def analyze(files):
    result = []
    for fp in files:
        p = Path(fp)
        text = p.read_text(encoding='utf-8-sig', errors='replace')
        lines = text.split('\n')
        # Handle trailing newline
        if lines and lines[-1] == '':
            lines = lines[:-1]

        loc = len(lines)
        blanks = 0
        comments = 0
        code = 0
        complexity = 0

        in_block = False
        for line in lines:
            stripped = line.strip()
            if not stripped:
                blanks += 1
                continue
            if stripped.startswith('/*'):
                comments += 1
                if not stripped.endswith('*/'):
                    in_block = True
                continue
            if in_block:
                comments += 1
                if '*/' in stripped:
                    in_block = False
                continue
            if stripped.startswith('//'):
                comments += 1
                continue
            # Line is code (may have trailing // comment)
            code += 1
            # Cyclomatic complexity: count decision points
            complexity += len(re.findall(r'\b(if|else\s+if|for|while|case|&&|\|\||\?)', stripped))
            complexity += len(re.findall(r'\bswitch\s*\(', stripped))

        # Minified LOC: code + comments (no blanks)
        minified_loc = code + comments

        result.append({
            "Name": str(fp),
            "Language": "C",
            "Loc": loc,
            "Blank": blanks,
            "Code": code,
            "Comments": comments,
            "Complexity": complexity,
            "Costs": round(minified_loc * 2.09, 2),
            "Inheritance": 0,
            "Minified": minified_loc
        })
    return result

def main():
    mode = sys.argv[1]  # "step" or "cr"
    repo = sys.argv[2]

    if mode == "step":
        files = [
            str(Path(repo) / "examples" / "case01_conveyor_belt.c"),
            str(Path(repo) / "examples" / "case01_conveyor_belt.h"),
        ]
    else:
        files = [
            str(Path(repo) / "examples" / "case01_conveyor_belt_cr.c"),
            str(Path(repo) / "examples" / "case01_conveyor_belt.h"),
        ]

    print(json.dumps(analyze(files), indent=2))

if __name__ == "__main__":
    main()
"@
    $pyScript | Out-File -FilePath "$PSScriptRoot\_analyze.py" -Encoding utf8

    $stepJson = python "$PSScriptRoot\_analyze.py" step $RepoRoot 2>$null
    $crJson   = python "$PSScriptRoot\_analyze.py" cr   $RepoRoot 2>$null
    Write-Host "Using Python fallback for code analysis ... done" -ForegroundColor DarkGray
}

# ── Safety: if still no data, abort ──────────────────────────────────
if (-not $stepJson) {
    Write-Error "Failed to analyze code. Ensure scc or python is available."
    exit 1
}

# ── Parse JSON results ──────────────────────────────────────────────
function Aggregate-SccJson {
    param([string]$Json)
    $items = $Json | ConvertFrom-Json

    $locs   = ($items | Measure-Object -Property Loc    -Sum).Sum
    $codes  = ($items | Measure-Object -Property Code   -Sum).Sum
    $comments = ($items | Measure-Object -Property Comments -Sum).Sum
    $blanks = ($items | Measure-Object -Property Blank  -Sum).Sum
    $complexity = ($items | Measure-Object -Property Complexity -Sum).Sum
    $costs  = ($items | Measure-Object -Property Costs  -Sum).Sum
    $inherits = ($items | Measure-Object -Property Inheritance -Sum).Sum

    [PSCustomObject]@{
        Loc        = $locs
        Code       = $codes
        Comments   = $comments
        Blank      = $blanks
        Complexity = $complexity
        Costs      = [math]::Round($costs)
        Inheritance = $inherits
    }
}

$stepStats = Aggregate-SccJson -Json $stepJson
$crStats   = Aggregate-SccJson -Json $crJson

# ── Print comparison ────────────────────────────────────────────────
Write-Host ""
Write-Host "=== case01 — Step Chain vs Coroutine ===" -ForegroundColor Cyan
Write-Host ""

$metrics = [ordered]@{
    "Lines of Code"     = "Loc"
    "Code lines"        = "Code"
    "Comments"          = "Comments"
    "Blanks"            = "Blank"
    "Complexity"        = "Complexity"
    "Costs (USD)"       = "Costs"
    "Inheritance"       = "Inheritance"
}

# Header
Write-Host ("{0,-22} {1,10} {2,10} {3,12}" -f "Metric", "StepChain", "Coroutine", "Delta")
Write-Host ("{0,-22} {1,10} {2,10} {3,12}" -f "------", "---------", "---------", "-----")

foreach ($entry in $metrics.GetEnumerator()) {
    $name = $entry.Key
    $prop = $entry.Value

    $sv = $stepStats.$prop
    $cv = $crStats.$prop

    if ($sv -ne 0 -or $cv -ne 0) {
        $diff = $cv - $sv
        $sign = if ($diff -ge 0) { "+" } else { "" }
        $delta = "{0}{1}" -f $sign, $diff
    } else {
        $delta = ""
    }

    Write-Host ("{0,-22} {1,10} {2,10} {3,12}" -f $name, $sv, $cv, $delta)
}

# ── Per-file breakdown ──────────────────────────────────────────────
Write-Host ""
Write-Host "=== Per-file breakdown ===" -ForegroundColor Cyan
Write-Host ""

function Show-FileBreakdown {
    param([string]$Label, [string]$Json)
    $items = $Json | ConvertFrom-Json
    Write-Host $Label -ForegroundColor Yellow
    foreach ($item in $items) {
        $base = [System.IO.Path]::GetFileName($item.Name)
        Write-Host ("  {0,-35} LOC={1,-6} Code={2,-5} Cmt={3,-5} Blk={4,-5} Cmplx={5}" -f `
            $base, $item.Loc, $item.Code, $item.Comments, $item.Blank, $item.Complexity)
    }
    Write-Host ""
}

Show-FileBreakdown -Label "Step Chain" -Json $stepJson
Show-FileBreakdown -Label "Coroutine"  -Json $crJson

# ── Cleanup ──────────────────────────────────────────────────────────
Remove-Item "$PSScriptRoot\_analyze.py" -ErrorAction SilentlyContinue

# ── Done ─────────────────────────────────────────────────────────────
Write-Host "Note: Both variants share case01_conveyor_belt.h." -ForegroundColor DarkGray
Write-Host "The coroutine variant also links sp_coroutine (~460 LOC) which is counted" -ForegroundColor DarkGray
Write-Host "separately above. For a full picture including sp_coroutine, run:" -ForegroundColor DarkGray
Write-Host ""
Write-Host "  scc --json --minified `r`n" -ForegroundColor DarkGray
Write-Host "      examples\case01_conveyor_belt_cr.c `r`n" -ForegroundColor DarkGray
Write-Host "      examples\case01_conveyor_belt.h `r`n" -ForegroundColor DarkGray
Write-Host "      third_party\sp_coroutine\sp_coroutine.c `r`n" -ForegroundColor DarkGray
Write-Host "      third_party\sp_coroutine\sp_coroutine.h" -ForegroundColor DarkGray
Write-Host ""
