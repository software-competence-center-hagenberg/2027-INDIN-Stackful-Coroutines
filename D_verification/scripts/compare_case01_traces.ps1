param(
    [string]$TraceDir = (Join-Path $PSScriptRoot '../trace_results/gate_results/allcases'),
    [switch]$FailOnDifference
)

$fields = @('scan', 'time_ms', 'StartBtn', 'StopBtn', 'JamSensor', 'EStop',
            'ConveyorMotor', 'FaultLamp', 'State')

function Read-Trace([string]$Path) {
    if (-not (Test-Path -LiteralPath $Path)) { throw "Missing trace: $Path" }
    $content = [IO.File]::ReadAllText((Resolve-Path -LiteralPath $Path))
    return @([regex]::Matches($content, 'TRACE01,([^\r\n]+)') |
        ForEach-Object { $_.Groups[1].Value.Split(',') })
}

$differenceCount = 0
foreach ($version in @('IG-Q', 'DG-Q', 'DG-G')) {
    $step = Read-Trace (Join-Path $TraceDir "$version-step.txt")
    $coro = Read-Trace (Join-Path $TraceDir "$version-coroutine.txt")
    if ($step.Count % $fields.Count -ne 0 -or $coro.Count % $fields.Count -ne 0) {
        throw "Malformed trace for $version"
    }
    $stepRows = [int]($step.Count / $fields.Count)
    $coroRows = [int]($coro.Count / $fields.Count)
    if ($stepRows -eq 0 -or $coroRows -eq 0) {
        throw "Missing Case 01 rows for $version"
    }
    $startup = if ($version -eq 'IG-Q') { 0 } else { 1 }
    $difference = $null
    for ($row = 0; $row -lt [Math]::Min($stepRows, $coroRows - $startup) -and -not $difference; $row++) {
        for ($col = 1; $col -lt $fields.Count; $col++) {
            $stepIndex = $row * $fields.Count + $col
            $coroIndex = ($row + $startup) * $fields.Count + $col
            if ($step[$stepIndex] -ne $coro[$coroIndex]) {
                $difference = "scan $row $($fields[$col]): step=$($step[$stepIndex]) coroutine=$($coro[$coroIndex])"
                break
            }
        }
    }
    if ($difference) {
        ++$differenceCount
        Write-Output "$version DIFFERENT ($difference)"
    } elseif ($stepRows -ne $coroRows - $startup) {
        ++$differenceCount
        Write-Output "$version DIFFERENT (row count: step=$stepRows coroutine=$($coroRows - $startup))"
    } else {
        Write-Output "$version MATCH ($stepRows rows)"
    }
}
if ($FailOnDifference -and $differenceCount -gt 0) {
    throw "$differenceCount Case 01 trace comparisons differ"
}
