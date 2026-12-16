param(
    [string]$TraceDir = (Join-Path $PSScriptRoot '../trace_results/gate_results/allcases'),
    [switch]$FailOnDifference
)

function Get-Fields([string]$Header, [string]$Group) {
    $source = [IO.File]::ReadAllText((Resolve-Path -LiteralPath $Header))
    $match = [regex]::Match($source, 'struct\s*\{(?<body>[^{}]*)\}\s*' + $Group + '\s*;', 'Singleline')
    if (-not $match.Success) { throw "Cannot find $Group in $Header" }
    $body = $match.Groups['body'].Value
    $body = [regex]::Replace($body, '/\*.*?\*/', '', 'Singleline')
    $body = [regex]::Replace($body, '//[^\r\n]*', '')
    $fields = [Collections.Generic.List[object]]::new()
    $offset = 0
    foreach ($statement in $body.Split(';')) {
        $statement = $statement.Trim()
        if (-not $statement) { continue }
        $declaration = [regex]::Match($statement, '^plc_(bool|int|real|time)_t\s+(.+)$')
        if (-not $declaration.Success) { throw "Unsupported declaration '$statement' in $Header" }
        $kind = $declaration.Groups[1].Value
        $size = if ($kind -eq 'bool') { 1 } else { 4 }
        foreach ($part in $declaration.Groups[2].Value.Split(',')) {
            $field = [regex]::Match($part.Trim(), '^([A-Za-z_]\w*)(?:\[(\w+)\])?$')
            if (-not $field.Success) { throw "Unsupported field '$part' in $Header" }
            $count = 1
            if ($field.Groups[2].Success) {
                $limit = $field.Groups[2].Value
                if ($limit -match '^\d+$') { $count = [int]$limit }
                else {
                    $definition = [regex]::Match($source, '(?m)^\s*#define\s+' + [regex]::Escape($limit) + '\s+(\d+)\b')
                    if (-not $definition.Success) { throw "Unknown array size $limit in $Header" }
                    $count = [int]$definition.Groups[1].Value
                }
            }
            $offset = [int]([Math]::Ceiling($offset / [double]$size) * $size)
            for ($i = 0; $i -lt $count; ++$i) {
                $name = $field.Groups[1].Value
                if ($count -gt 1) { $name += "[$i]" }
                $fields.Add([pscustomobject]@{Name=$name; Kind=$kind; Offset=$offset; Size=$size})
                $offset += $size
            }
        }
    }
    return $fields.ToArray()
}

function Get-Values([string]$Hex, $Fields) {
    $bytes = [Convert]::FromHexString($Hex)
    $values = [ordered]@{}
    foreach ($field in $Fields) {
        if ($field.Offset + $field.Size -gt $bytes.Length) { throw "Trace shorter than field $($field.Name)" }
        $value = switch ($field.Kind) {
            'bool' { [int]$bytes[$field.Offset] }
            'real' { [BitConverter]::ToSingle($bytes, $field.Offset) }
            'int' { [BitConverter]::ToInt32($bytes, $field.Offset) }
            'time' { [BitConverter]::ToUInt32($bytes, $field.Offset) }
        }
        $values[$field.Name] = $value
    }
    return $values
}

function Get-Rows([string]$Path, [string]$Id) {
    $text = [IO.File]::ReadAllText((Resolve-Path -LiteralPath $Path))
    $pattern = 'TRACE,' + $Id + ',(\d+),(\d+),([0-9a-f]+),([0-9a-f]+)'
    $rows = @([regex]::Matches($text, $pattern) | ForEach-Object {
        [pscustomobject]@{Time=[int]$_.Groups[2].Value; Input=$_.Groups[3].Value; Output=$_.Groups[4].Value}
    })
    if ($rows.Count -eq 0) { throw "No Case $Id trace rows in $Path" }
    return $rows
}

function Compare-Values($A, $B, [string]$Group) {
    foreach ($key in $A.Keys) {
        $x = $A[$key]; $y = $B[$key]
        if ($x -is [float] -or $y -is [float]) {
            $equal = [Math]::Abs($x - $y) -le (0.00001 * [Math]::Max(1, [Math]::Max([Math]::Abs($x), [Math]::Abs($y))))
        } else { $equal = $x -eq $y }
        if (-not $equal) { return "$Group.$key step=$x coroutine=$y" }
    }
    return $null
}

$differenceCount = 0
foreach ($version in @('IG-Q', 'DG-Q', 'DG-G')) {
    Write-Output "VERSION $version"
    for ($number = 2; $number -le 25; ++$number) {
        $id = '{0:00}' -f $number
        $header = Get-ChildItem (Join-Path (Join-Path $PSScriptRoot "..\..\C_implementations\$version") 'examples') -Filter "case${id}_*.h" | Select-Object -First 1
        if (-not $header) { throw "No header for $version case $id" }
        $inputs = Get-Fields $header.FullName 'In'
        $outputs = Get-Fields $header.FullName 'Out'
        $step = Get-Rows (Join-Path $TraceDir "$version-step.txt") $id
        $coro = Get-Rows (Join-Path $TraceDir "$version-coroutine.txt") $id
        $startup = if ($version -eq 'IG-Q') { 0 } else { 1 }
        $difference = $null
        $limit = [Math]::Min($step.Count, $coro.Count - $startup)
        for ($row = 0; $row -lt $limit -and -not $difference; ++$row) {
            $s = $step[$row]; $c = $coro[$row + $startup]
            if ($s.Time -ne $c.Time) { $difference = "time at row $row step=$($s.Time) coroutine=$($c.Time)"; break }
            $difference = Compare-Values (Get-Values $s.Input $inputs) (Get-Values $c.Input $inputs) 'In'
            if ($difference) { $difference = "row $row $difference"; break }
            $difference = Compare-Values (Get-Values $s.Output $outputs) (Get-Values $c.Output $outputs) 'Out'
            if ($difference) { $difference = "row $row $difference" }
        }
        if (-not $difference -and $step.Count -ne $coro.Count - $startup) {
            $difference = "row count step=$($step.Count) coroutine=$($coro.Count - $startup)"
        }
        if ($difference) { ++$differenceCount; Write-Output "$id DIFFERENT $difference" }
        else { Write-Output "$id MATCH $($step.Count) scans" }
    }
}
if ($FailOnDifference -and $differenceCount -gt 0) {
    throw "$differenceCount trace comparisons differ"
}
