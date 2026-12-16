# run_metrics.ps1 — One-command metrics pipeline for PLC-style example repos.
#
# What it does, in order:
#   1. Checks dependencies (python, scc, clang-tidy)
#   2. Auto-generates compile_commands.json (only when stale / missing)
#   3. Ensures .clang-tidy exists with the cognitive-complexity check at
#      threshold 0 (the missing-file bug that silently zeroed step results)
#   4. Runs ../scoring_algorithm/metrics.py for both file sets
#   5. Runs ../scoring_algorithm/clang_tidy_cognitive.py for the selected root
#   6. Saves results to <Root>\{stepchain,coroutine}_metrics.txt and
#      <Root>\{stepchain,coroutine}_complexity.txt
#   With -Csv, also writes machine-readable CSV under -CsvDir:
#      stepchain_metrics.csv, coroutine_metrics.csv,
#      cognitive_summary.csv, cognitive_functions.csv
#
# Usage:
#   From the appendix root (IG-Q is the default implementation):
#   .\E_metrics\measurement_scripts\run_metrics.ps1 -Csv
#   .\E_metrics\measurement_scripts\run_metrics.ps1 -Root .\C_implementations\DG-Q -Csv
#   .\E_metrics\measurement_scripts\run_metrics.ps1 -Check
#   CSV defaults to <Root>\csv; use -CsvDir to select another output directory.
#
# Exit code 0 = all steps OK, 1 = one or more steps failed.

[CmdletBinding()]
param(
    [string]$Root = (Join-Path $PSScriptRoot '../../C_implementations/IG-Q'),
    [string]$Python,              # interpreter override (default: python on PATH)
    [string]$ExamplesDir,          # default: <Root>\examples
    [string]$CoroSuffix = '_cr',   # coroutine variant filename suffix, e.g. case01_name_cr.c
    [switch]$Check,                # only verify dependencies and prerequisites
    [switch]$NoSave,               # print to console but do not write .txt files,
    [switch]$Csv,                  # additionally write machine-readable CSV
    [string]$CsvDir,               # CSV output dir (default: <Root>\csv)
    [switch]$SkipCompileDb,        # never touch compile_commands.json
    [switch]$OverrideClangTidy     # rewrite .clang-tidy even if it already exists
)

$ErrorActionPreference = 'Stop'
$Root = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Root)
$ScoringDir = Join-Path (Split-Path -Parent $PSScriptRoot) 'scoring_algorithm'
$CompileDbGenerator = Join-Path $Root 'scripts/gen_compile_commands.py'
$Examples = if ($ExamplesDir) { $ExamplesDir } else { Join-Path $Root 'examples' }
$Examples = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Examples)
$StepFiles = @()
$CoroFiles = @()
$Warnings = @()

function Step([string]$Msg) { Write-Host "`n=== $Msg ===" -ForegroundColor Cyan }
function Warn([string]$Msg) {
    Write-Host "  WARNING: $Msg" -ForegroundColor Yellow
    $script:Warnings += $Msg
}
function Fail([string]$Msg) {
    Write-Host "  ERROR:   $Msg" -ForegroundColor Red
    $script:Warnings += $Msg
    $script:Failed = $true
}

if (-not (Test-Path $Examples)) {
    Write-Host "ERROR: examples directory not found: $Examples" -ForegroundColor Red
    exit 1
}

# Discover file sets. The step set must EXCLUDE coroutine variants — a bare
# case[0-9]*.c glob matches both, which is how the original inflated totals happened.
$StepFiles = @(Get-ChildItem (Join-Path $Examples '*.c') |
    Where-Object { $_.Name -notlike "*${CoroSuffix}.c" } | ForEach-Object { $_.FullName })
$CoroFiles = @(Get-ChildItem (Join-Path $Examples '*.c') |
    Where-Object { $_.Name -like "*${CoroSuffix}.c" } | ForEach-Object { $_.FullName })

if ($StepFiles.Count -eq 0 -or $CoroFiles.Count -eq 0) {
    Write-Host "ERROR: could not discover case files in $Examples (step: $($StepFiles.Count), coroutine: $($CoroFiles.Count))." -ForegroundColor Red
    Write-Host "  Adjust -CoroSuffix if your coroutine variants use a different suffix." -ForegroundColor Red
    exit 1
}

function Get-Exe([string]$Name) {
    $cmd = Get-Command $Name -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }
    # clang-tidy: common LLVM install location
    if ($Name -eq 'clang-tidy') {
        $cand = Join-Path ${env:ProgramFiles} 'LLVM\bin\clang-tidy.exe'
        if (Test-Path $cand) { return $cand }
    }
    return $null
}

# ── 1. Dependencies ───────────────────────────────────────────────────────────
Step '1/5 Dependencies'
$Python = if ($Python) { $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Python) } else { Get-Exe 'python' }
if ($Python) { Write-Host "  python:     $Python" } else { Fail 'python not found on PATH' }

$Scc = Get-Exe 'scc'
if ($Scc) { Write-Host "  scc:        $Scc" }
else { Fail "scc not found — install with: winget install BenBoyter.scc (then open a NEW shell)" }

$ClangTidy = Get-Exe 'clang-tidy'
if ($ClangTidy) { Write-Host "  clang-tidy: $ClangTidy" }
else { Fail "clang-tidy not found — install with: winget install LLVM.LLVM (then open a NEW shell)" }

$Lizard = $null
if ($Python) {
    $LizardVersion = & $Python -m lizard --version 2>$null
    if ($LASTEXITCODE -eq 0) { $Lizard = "python -m lizard ($LizardVersion)" }
}
if ($Lizard) {
    Write-Host "  lizard:     $Lizard"
} else {
    Fail "lizard not found — install with: pip install lizard (then open a NEW shell)"
}

if (-not $Check -and $Warnings.Count) {
    Write-Host 'Aborting: dependencies missing (see above).' -ForegroundColor Red
    exit 1
}

if ($Check) {
    Step 'Prerequisites'
}
if (-not $Check) {
    # ── 2. Compile database ──────────────────────────────────────────────
    Step '2/5 Compile database'
    $Cdb = Join-Path $Root 'compile_commands.json'
    $CdbStale = $true
    if (Test-Path $Cdb) {
        $NewestSrc = (Get-ChildItem (Join-Path $Examples '*.c') | Sort-Object LastWriteTime -Descending | Select-Object -First 1).LastWriteTime
        $CdbStale = (Get-Item $Cdb).LastWriteTime -lt $NewestSrc
        Write-Host "  $Cdb exists$(if ($CdbStale) { ' (stale — newest .c is newer)' } else { ' (current)' })"
    }
    else {
        Write-Host '  compile_commands.json missing'
    }
    if ($SkipCompileDb) {
        if ($CdbStale -or -not (Test-Path $Cdb)) {
            Warn "compile_commands.json missing/stale and -SkipCompileDb set — clang-tidy results may be incomplete. Generate with: python scripts/gen_compile_commands.py"
        }
    }
    elseif ($CdbStale -or -not (Test-Path $Cdb)) {
        if (Test-Path -LiteralPath $CompileDbGenerator) {
            & $Python $CompileDbGenerator
            if ($LASTEXITCODE -ne 0) { throw 'Compile-database generation failed.' }
        }
        else {
            Warn "scripts/gen_compile_commands.py not found — generate compile_commands.json manually (clang-tidy results may be incomplete)."
        }
    }

    # ── 3. .clang-tidy (threshold 0!) ────────────────────────────────────
    Step '3/5 .clang-tidy'
    $TidyCfg = Join-Path $Root '.clang-tidy'
    $TidyContent = @"
---
Checks: "-*,readability-function-cognitive-complexity"
WarningsAsErrors: ""
HeaderFilterRegex: ".*"
CheckOptions:
  - key: readability-function-cognitive-complexity.Threshold
    value: '0'
...
"@
    if (-not (Test-Path $TidyCfg)) {
        Set-Content -Path $TidyCfg -Value $TidyContent -Encoding utf8
        Write-Host "  created $TidyCfg (threshold 0)"
    }
    else {
        $cur = Get-Content $TidyCfg -Raw
        $hasCheck = $cur -match "readability-function-cognitive-complexity"
        $threshold0 = ($cur -match "value:\s*'0'" -or $cur -match "value:\s*0\b")
        if ($hasCheck -and $threshold0) {
            Write-Host "  $TidyCfg OK (cognitive check enabled, threshold 0)"
        }
        elseif ($hasCheck) {
            Warn ".clang-tidy does not set the cognitive-complexity threshold to 0 — results may be truncated at the default (25). Use -OverrideClangTidy to rewrite it."
        }
        else {
            Warn '.clang-tidy does not enable readability-function-cognitive-complexity. Use -OverrideClangTidy to rewrite it.'
        }
        if ($OverrideClangTidy) {
            Set-Content -Path $TidyCfg -Value $TidyContent -Encoding utf8
            Write-Host "  rewrote $TidyCfg (threshold 0) per -OverrideClangTidy"
        }
    }
}

if ($Check) {
    Step 'Check complete'
    if ($Warnings.Count -eq 0) {
        Write-Host 'All checks passed.' -ForegroundColor Green
        exit 0
    }
    Write-Host "$($Warnings.Count) problem(s) found — see above." -ForegroundColor Red
    exit 1
}

if (-not $Python -or -not $Scc) {
    Write-Host "`nAborting: dependencies missing (see above)." -ForegroundColor Red
    exit 1
}

# ── 4. Per-file metrics (scc + custom counters) ──────────────────────────────
Step "4/5 Per-file metrics  (step-chain: $($StepFiles.Count) files, coroutine: $($CoroFiles.Count) files)"
$Save = { param($Out, $Content)
    if (-not $NoSave) {
        Set-Content -Path (Join-Path $Root $Out) -Value $Content -Encoding utf8
        Write-Host "  saved -> $(Join-Path $Root $Out)"
    }
    else { $Content }
}

# CSV output dir (only created when -Csv is requested)
$CsvDirOut = $null
if ($Csv) {
    $CsvDirOut = if ($CsvDir) { $CsvDir } else { Join-Path $Root 'csv' }
    New-Item -ItemType Directory -Force -Path $CsvDirOut | Out-Null
    Write-Host "  CSV output -> $CsvDirOut"
}
$stepCsvArgs = if ($Csv) { @('--csv', (Join-Path $CsvDirOut 'stepchain_metrics.csv'), '--base', $Root) } else { @() }
$coroCsvArgs = if ($Csv) { @('--csv', (Join-Path $CsvDirOut 'coroutine_metrics.csv'), '--base', $Root) } else { @() }

$stepOut = & $Python (Join-Path $ScoringDir 'metrics.py') @StepFiles @stepCsvArgs
if ($LASTEXITCODE -ne 0) { Fail 'metrics.py failed on the step-chain set' }
else { & $Save 'stepchain_metrics.txt' $stepOut }

$coroOut = & $Python (Join-Path $ScoringDir 'metrics.py') @CoroFiles @coroCsvArgs
if ($LASTEXITCODE -ne 0) { Fail 'metrics.py failed on the coroutine set' }
else { & $Save 'coroutine_metrics.txt' $coroOut }

# ── 5. Per-function cognitive complexity (clang-tidy) ────────────────────────
Step '5/5 Cognitive complexity (clang-tidy)'
$complexityOut = $null
if (-not $ClangTidy) {
    Fail 'skipping cognitive complexity — clang-tidy unavailable'
}
elseif (-not (Test-Path (Join-Path $ScoringDir 'clang_tidy_cognitive.py'))) {
    Warn 'scripts/clang_tidy_cognitive.py not found — skipped'
}
else {
    # clang-tidy is invoked per file (50 invocations); give it room.
    $complexityArgs = @('--root', $Root, '--examples-dir', $Examples, '--coro-suffix', $CoroSuffix, '--clang-tidy', $ClangTidy)
    if ($Csv) { $complexityArgs += @('--csv', $CsvDirOut) }
    $raw = & $Python (Join-Path $ScoringDir 'clang_tidy_cognitive.py') @complexityArgs 2>&1
    if ($LASTEXITCODE -ne 0) { Fail 'clang_tidy_cognitive.py failed' }
    else {
        # Keep the .txt clean: drop the "CSV written:" notices that ride on stderr.
        $complexityOut = $raw | Where-Object { $_ -notmatch '^CSV written:' }
        & $Save 'stepchain_complexity.txt' $complexityOut
    }
}

# ── Summary ────────────────────────────────────────────────────────────────────
Step 'Summary'
if ($complexityOut) {
    # Echo the per-case table (skip the verbose per-function breakdown)
    $table = $complexityOut | Where-Object { $_ -match '^(Case|\s*\d+\s|---|clang-tidy|  LLVM|Cases analyzed)' -or $_ -match 'Total \(' }
    $table | Select-Object -First 35 | ForEach-Object { Write-Host "  $_" }
}
if ($Warnings.Count -eq 0) {
    Write-Host "`nDone — all metrics generated." -ForegroundColor Green
    exit 0
}
else {
    Write-Host "`nDone with $($Warnings.Count) problem(s) — review the warnings above." -ForegroundColor Yellow
    exit 1
}
