param(
    [string]$BuildRoot = (Join-Path $PSScriptRoot '../_trace_trial/equivalence_build'),
    [string]$TraceDir = (Join-Path $PSScriptRoot '../_trace_trial/equivalence_results'),
    [string]$Generator,
    [string]$CCompiler,
    [string]$MakeProgram,
    [string]$CFlags
)

$ErrorActionPreference = 'Stop'
New-Item -ItemType Directory -Path $BuildRoot, $TraceDir -Force | Out-Null
$buildRootPath = (Resolve-Path -LiteralPath $BuildRoot).Path
$traceDirPath = (Resolve-Path -LiteralPath $TraceDir).Path

function Invoke-Checked([string]$Program, [string[]]$Arguments, [string]$Log) {
    & $Program @Arguments *> $Log
    if ($LASTEXITCODE -ne 0) {
        $tail = (Get-Content -LiteralPath $Log -Tail 20) -join [Environment]::NewLine
        throw "$Program failed with exit code $LASTEXITCODE. Log: $Log`n$tail"
    }
}

$oldCases = [Environment]::GetEnvironmentVariable('PLC_TRACE_CASES', 'Process')
$oldCase01 = [Environment]::GetEnvironmentVariable('PLC_TRACE_CASE01', 'Process')
try {
    [Environment]::SetEnvironmentVariable('PLC_TRACE_CASES', '1', 'Process')
    [Environment]::SetEnvironmentVariable('PLC_TRACE_CASE01', '1', 'Process')

    foreach ($version in @('IG-Q', 'DG-Q', 'DG-G')) {
        foreach ($variant in @('step', 'coroutine')) {
            $label = "$version-$variant"
            $source = Join-Path (Join-Path $PSScriptRoot '../../C_implementations') $version
            $build = Join-Path $buildRootPath $label
            $enabled = if ($variant -eq 'coroutine') { 'ON' } else { 'OFF' }
            $configure = @('-S', $source, '-B', $build,
                           "-DUSE_COROUTINE=$enabled", '-DCMAKE_BUILD_TYPE=Release')
            if ($Generator) { $configure += @('-G', $Generator) }
            if ($CCompiler) { $configure += "-DCMAKE_C_COMPILER=$CCompiler" }
            if ($MakeProgram) { $configure += "-DCMAKE_MAKE_PROGRAM=$MakeProgram" }
            if ($CFlags) { $configure += "-DCMAKE_C_FLAGS=$CFlags" }

            Write-Output "Building $label"
            Invoke-Checked 'cmake' $configure (Join-Path $traceDirPath "$label-configure.log")
            Invoke-Checked 'cmake' @('--build', $build, '--config', 'Release',
                                    '--target', 'plc_test_runner', '--parallel', '8') `
                           (Join-Path $traceDirPath "$label-build.log")

            $runner = @((Join-Path $build 'Release/plc_test_runner.exe'),
                        (Join-Path $build 'plc_test_runner.exe')) |
                      Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
            if (-not $runner) { throw "No plc_test_runner.exe in $build" }
            $trace = Join-Path $traceDirPath "$label.txt"
            Invoke-Checked $runner @() $trace
            $summary = [IO.File]::ReadAllText($trace)
            if ($summary -notmatch 'Test Summary: 25/25 passed') {
                throw "$label did not pass all 25 functional tests; see $trace"
            }
        }
    }
} finally {
    [Environment]::SetEnvironmentVariable('PLC_TRACE_CASES', $oldCases, 'Process')
    [Environment]::SetEnvironmentVariable('PLC_TRACE_CASE01', $oldCase01, 'Process')
}

$case01 = @(& (Join-Path $PSScriptRoot 'compare_case01_traces.ps1') -TraceDir $traceDirPath)
$other = @(& (Join-Path $PSScriptRoot 'compare_all_traces.ps1') -TraceDir $traceDirPath)
$comparison = @('# Case 01') + $case01 + @('', '# Cases 02-25') + $other
$comparisonPath = Join-Path $traceDirPath 'comparison.txt'
$comparison | Set-Content -LiteralPath $comparisonPath

$results = @($case01 + $other | Where-Object { $_ -match '\b(MATCH|DIFFERENT)\b' })
$differences = @($results | Where-Object { $_ -match '\bDIFFERENT\b' })
if ($results.Count -ne 75) {
    throw "Expected 75 case comparisons, got $($results.Count); see $comparisonPath"
}
Write-Output "Compared 75 case pairs: $($results.Count - $differences.Count) match, $($differences.Count) differ."
$differences | ForEach-Object { Write-Output $_ }
Write-Output "Full results: $comparisonPath"
if ($differences.Count -gt 0) { throw 'Trace equivalence gate failed' }
