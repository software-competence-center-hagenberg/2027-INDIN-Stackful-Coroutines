# Summarize paired step-chain/coroutine metrics by implemented normal-path waits.
# Run from any directory: pwsh -File codesamples/analyze_ordered_waits.ps1

$ErrorActionPreference = 'Stop'
$culture = [System.Globalization.CultureInfo]::InvariantCulture
$root = Split-Path -Parent $PSScriptRoot   # E_metrics
$repos = @('IG-Q', 'DG-Q', 'DG-G')
$metrics = @(
    @{ Name = 'code_loc'; Step = 'step_scc_code'; Coro = 'coro_scc_code'; Delta = 'delta_scc_code'; Percent = 'delta_pct_scc_code' },
    @{ Name = 'scc_cyclomatic'; Step = 'step_scc_complexity'; Coro = 'coro_scc_complexity'; Delta = 'delta_scc_complexity'; Percent = 'delta_pct_scc_complexity' },
    @{ Name = 'lizard_cyclomatic'; Step = 'step_lizard_cyclo'; Coro = 'coro_lizard_cyclo'; Delta = 'delta_lizard_cyclo'; Percent = 'delta_pct_lizard_cyclo' },
    @{ Name = 'custom_cognitive'; Step = 'step_custom_cognitive'; Coro = 'coro_custom_cognitive'; Delta = 'delta_custom_cognitive'; Percent = 'delta_pct_custom_cognitive' },
    @{ Name = 'clang_cognitive_ignore_macros'; Step = 'cog_clangtidy_step_total_nomacro'; Coro = 'cog_clangtidy_coro_total_nomacro'; Delta = 'cog_clangtidy_delta_nomacro'; Percent = 'cog_clangtidy_delta_pct_nomacro' },
    @{ Name = 'clang_cognitive_count_macros'; Step = 'cog_clangtidy_step_total'; Coro = 'cog_clangtidy_coro_total'; Delta = 'cog_delta_total'; Percent = 'cog_delta_pct_total' }
)

$comparison = @(Import-Csv (Join-Path $root 'raw_metrics/comparison_all.csv') |
    Where-Object { $_.repo -in $repos -and [int]$_.case -ge 1 -and [int]$_.case -le 25 })
$waits = @(Import-Csv (Join-Path $root 'ordered_waits/ordered_waits_by_implementation.csv'))
$joined = @()
foreach ($repo in $repos) {
    foreach ($case in 1..25) {
        $match = @($comparison | Where-Object { $_.repo -eq $repo -and [int]$_.case -eq $case })
        $waitMatch = @($waits | Where-Object { [int]$_.case -eq $case })
        if ($match.Count -ne 1 -or $waitMatch.Count -ne 1) {
            throw "Expected one comparison and wait row for $repo case $case; got $($match.Count) and $($waitMatch.Count)."
        }
        $count = [int]::Parse($waitMatch[0].$repo, $culture)
        if ($count -lt 0) { throw "Negative wait count for $repo case $case." }
        $joined += [pscustomobject]@{ Repo = $repo; Case = $case; Waits = $count; Data = $match[0] }
    }
}

$groups = @('all') + @($joined | ForEach-Object { $_.Waits } | Sort-Object -Unique |
    ForEach-Object { [string]$_ }) + @('2+')
$out = @()
foreach ($repo in $repos) {
    $repoRows = @($joined | Where-Object Repo -eq $repo)
    foreach ($group in $groups) {
        $rows = @(switch ($group) {
            'all' { $repoRows }
            '2+' { $repoRows | Where-Object Waits -ge 2 }
            default { $repoRows | Where-Object Waits -eq ([int]$group) }
        })
        if ($rows.Count -eq 0) { continue }
        foreach ($metric in $metrics) {
            $step = @($rows | ForEach-Object { [double]::Parse($_.Data.($metric.Step), $culture) })
            $coro = @($rows | ForEach-Object { [double]::Parse($_.Data.($metric.Coro), $culture) })
            $delta = @($rows | ForEach-Object { [double]::Parse($_.Data.($metric.Delta), $culture) })
            $percent = @($rows | ForEach-Object { [double]::Parse($_.Data.($metric.Percent), $culture) })
            for ($i = 0; $i -lt $rows.Count; $i++) {
                if ([math]::Abs(($coro[$i] - $step[$i]) - $delta[$i]) -gt 0.001) {
                    throw "Inconsistent delta for $repo case $($rows[$i].Case), $($metric.Name)."
                }
            }
            $out += [pscustomobject]@{
                repo = $repo
                ordered_waits = $group
                metric = $metric.Name
                cases = $rows.Count
                mean_step = ([double]($step | Measure-Object -Average).Average).ToString('0.00', $culture)
                mean_coroutine = ([double]($coro | Measure-Object -Average).Average).ToString('0.00', $culture)
                mean_delta = ([double]($delta | Measure-Object -Average).Average).ToString('0.00', $culture)
                mean_paired_pct_delta = ([double]($percent | Measure-Object -Average).Average).ToString('0.00', $culture)
                improved_cases = @($delta | Where-Object { $_ -lt 0 }).Count
                worsened_cases = @($delta | Where-Object { $_ -gt 0 }).Count
                unchanged_cases = @($delta | Where-Object { $_ -eq 0 }).Count
            }
        }
    }
}

$output = Join-Path $root 'ordered_waits/ordered_waits_metric_summary.csv'
$out | Export-Csv -Path $output -NoTypeInformation -Encoding UTF8
Write-Output "Wrote $($out.Count) summary rows to $output"
