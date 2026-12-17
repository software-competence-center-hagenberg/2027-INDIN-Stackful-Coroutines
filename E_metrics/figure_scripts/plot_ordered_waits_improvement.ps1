# Plot paired improvements by the number of ordered waits in each implementation.
# Run from any directory: pwsh -File codesamples/plot_ordered_waits_improvement.ps1

$ErrorActionPreference = 'Stop'
$culture = [System.Globalization.CultureInfo]::InvariantCulture
$root = Split-Path -Parent $PSScriptRoot   # E_metrics
$output = Join-Path $root 'figures/ordered_waits_improvement.svg'
$repos = @(
    @{ Key = 'IG-Q'; Label = 'IG-Q'; Color = '#2864a6'; Offset = -17 },
    @{ Key = 'DG-Q'; Label = 'DG-Q'; Color = '#18856d'; Offset = 0 },
    @{ Key = 'DG-G'; Label = 'DG-G'; Color = '#cb593f'; Offset = 17 }
)
$metrics = @(
    @{ Title = 'Custom cognitive'; Field = 'delta_custom_cognitive'; Low = -80; High = 80; Tick = 20; X = 88; Top = 205 },
    @{ Title = 'Clang cognitive (macros ignored)'; Field = 'cog_clangtidy_delta_nomacro'; Low = -10; High = 30; Tick = 10; X = 664; Top = 205 },
    @{ Title = 'SCC cyclomatic'; Field = 'delta_scc_complexity'; Low = -10; High = 20; Tick = 5; X = 88; Top = 675 },
    @{ Title = 'Lizard cyclomatic'; Field = 'delta_lizard_cyclo'; Low = -5; High = 15; Tick = 5; X = 664; Top = 675 }
)

function Num([double]$value) { $value.ToString('0.##', $culture) }
function Esc([string]$value) { [System.Security.SecurityElement]::Escape($value) }

$waits = @{}
foreach ($row in Import-Csv (Join-Path $root 'ordered_waits/ordered_waits_by_implementation.csv')) {
    $case = [int]$row.case
    if ($waits.ContainsKey($case)) { throw "Duplicate wait count for case $case" }
    $waits[$case] = $row
}
if ($waits.Count -ne 25) { throw 'Expected 25 wait-count rows.' }

$groups = @{}
foreach ($repo in $repos) {
    foreach ($count in 0..4) { $groups["$($repo.Key):$count"] = @() }
}
$seen = @{}
foreach ($row in Import-Csv (Join-Path $root 'raw_metrics/comparison_all.csv')) {
    $repo = $row.repo
    if ($repo -notin @($repos | ForEach-Object Key)) { continue }
    $case = [int]$row.case
    if ($case -lt 1 -or $case -gt 25) { continue }
    $key = "${repo}:$case"
    if ($seen.ContainsKey($key)) { throw "Duplicate metric row for $key" }
    $seen[$key] = $true
    $count = [int]$waits[$case].$repo
    if ($count -lt 0 -or $count -gt 4) { throw "Unsupported wait count $count for $key" }
    $groups["${repo}:$count"] += $row
}
if ($seen.Count -ne 75) { throw "Expected 75 paired metric rows; found $($seen.Count)" }

$svg = [System.Collections.Generic.List[string]]::new()
$svg.Add('<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="1220" viewBox="0 0 1200 1220" role="img" aria-labelledby="title desc">')
$svg.Add('<title id="title">Ordered waits and paired implementation improvement</title>')
$svg.Add('<desc id="desc">Four charts show mean improvement and observed case ranges for custom cognitive, clang cognitive, SCC cyclomatic, and Lizard cyclomatic complexity, grouped by zero to four implemented ordered waits and by reproduction.</desc>')
$svg.Add('<rect width="1200" height="1220" fill="#fffdf9"/>')
$svg.Add('<style>text{font-family:Arial,Helvetica,sans-serif;fill:#283544}.title{font-size:25px;font-weight:700}.sub{font-size:15px}.panel{font-size:19px;font-weight:700}.tick{font-size:13px}.small{font-size:12px}.foot{font-size:13px}</style>')
$svg.Add('<text class="title" x="60" y="45">Ordered waits and implementation improvement</text>')
$svg.Add('<text class="sub" x="60" y="74">Each point is a mean; bars span the smallest to largest paired improvement in that group.</text>')
$svg.Add('<text class="sub" x="60" y="97">Improvement = step-chain minus coroutine. Above zero means lower complexity for the coroutine.</text>')

$legendX = 80
foreach ($repo in $repos) {
    $svg.Add("<line x1=`"$(Num $legendX)`" y1=`"137`" x2=`"$(Num ($legendX + 34))`" y2=`"137`" stroke=`"$($repo.Color)`" stroke-width=`"3`"/>")
    $svg.Add("<circle cx=`"$(Num ($legendX + 17))`" cy=`"137`" r=`"6`" fill=`"$($repo.Color)`" stroke=`"white`" stroke-width=`"1.5`"/>")
    $svg.Add("<text class=`"sub`" x=`"$(Num ($legendX + 43))`" y=`"142`">$($repo.Label)</text>")
    $legendX += 150
}

$plotHeight = 350
$plotWidth = 460
foreach ($metric in $metrics) {
    $left = [double]$metric.X
    $right = $left + $plotWidth
    $plotTop = [double]$metric.Top
    $plotBottom = $plotTop + $plotHeight
    $svg.Add("<text class=`"panel`" x=`"$(Num $left)`" y=`"$(Num ($plotTop - 22))`">$(Esc $metric.Title)</text>")
    $svg.Add("<rect x=`"$(Num $left)`" y=`"$(Num $plotTop)`" width=`"$(Num $plotWidth)`" height=`"$(Num $plotHeight)`" fill=`"#ffffff`" stroke=`"#cbd3d6`"/>")
    for ($value = $metric.Low; $value -le $metric.High; $value += $metric.Tick) {
        $y = $plotBottom - ($value - $metric.Low) * $plotHeight / ($metric.High - $metric.Low)
        $stroke = if ($value -eq 0) { '#536471' } else { '#e2e8ea' }
        $thickness = if ($value -eq 0) { 1.7 } else { 1 }
        $svg.Add("<line x1=`"$(Num $left)`" y1=`"$(Num $y)`" x2=`"$(Num $right)`" y2=`"$(Num $y)`" stroke=`"$stroke`" stroke-width=`"$(Num $thickness)`"/>")
        $svg.Add("<text class=`"tick`" x=`"$(Num ($left - 11))`" y=`"$(Num ($y + 4))`" text-anchor=`"end`">$value</text>")
    }
    foreach ($count in 0..4) {
        $x = $left + 46 + $count * 92
        $svg.Add("<text class=`"tick`" x=`"$(Num $x)`" y=`"$(Num ($plotBottom + 22))`" text-anchor=`"middle`">$count</text>")
        foreach ($repo in $repos) {
            $rows = @($groups["$($repo.Key):$count"])
            if ($rows.Count -eq 0) { continue }
            $values = @($rows | ForEach-Object { -[double]::Parse($_.($metric.Field), $culture) })
            $mean = ($values | Measure-Object -Average).Average
            $min = ($values | Measure-Object -Minimum).Minimum
            $max = ($values | Measure-Object -Maximum).Maximum
            if ($min -lt $metric.Low -or $max -gt $metric.High) {
                throw "$($metric.Title) range [$min, $max] falls outside plotted limits for $($repo.Key) with $count waits."
            }
            $pointX = $x + $repo.Offset
            $minY = $plotBottom - ($min - $metric.Low) * $plotHeight / ($metric.High - $metric.Low)
            $maxY = $plotBottom - ($max - $metric.Low) * $plotHeight / ($metric.High - $metric.Low)
            $meanY = $plotBottom - ($mean - $metric.Low) * $plotHeight / ($metric.High - $metric.Low)
            $svg.Add("<line x1=`"$(Num $pointX)`" y1=`"$(Num $minY)`" x2=`"$(Num $pointX)`" y2=`"$(Num $maxY)`" stroke=`"$($repo.Color)`" stroke-width=`"2.5`"/>")
            foreach ($capY in @($minY, $maxY)) {
                $svg.Add("<line x1=`"$(Num ($pointX - 5))`" y1=`"$(Num $capY)`" x2=`"$(Num ($pointX + 5))`" y2=`"$(Num $capY)`" stroke=`"$($repo.Color)`" stroke-width=`"2.5`"/>")
            }
            $svg.Add("<circle cx=`"$(Num $pointX)`" cy=`"$(Num $meanY)`" r=`"6`" fill=`"$($repo.Color)`" stroke=`"white`" stroke-width=`"1.5`"/>")
        }
    }
    $svg.Add("<text class=`"sub`" x=`"$(Num (($left + $right) / 2))`" y=`"$(Num ($plotBottom + 52))`" text-anchor=`"middle`">Implemented ordered waits</text>")
}

$svg.Add('<text class="foot" x="60" y="1112">Group sizes (n), for wait counts 0 / 1 / 2 / 3 / 4:</text>')
$y = 1135
foreach ($repo in $repos) {
    $counts = @(0..4 | ForEach-Object { @($groups["$($repo.Key):$_"]).Count }) -join ' / '
    $svg.Add("<text class=`"foot`" x=`"70`" y=`"$(Num $y)`" style=`"fill:$($repo.Color)`">$($repo.Label): $counts</text>")
    $y += 20
}
$svg.Add('<text class="small" x="630" y="1157">Cases 01–25 in each reproduction. Ranges are observed minima–maxima, not confidence intervals.</text>')
$svg.Add('<text class="small" x="630" y="1177">Clang cognitive score ignores macro expansions and predicates inside wait macros.</text>')
$svg.Add('</svg>')

New-Item -ItemType Directory -Path (Split-Path $output) -Force | Out-Null
[System.IO.File]::WriteAllLines($output, $svg, [System.Text.UTF8Encoding]::new($false))
Write-Output "Wrote $output"
