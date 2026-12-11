# Compatible with Windows PowerShell 5.1 and PowerShell 7.
[CmdletBinding()]
param(
    [switch]$SkipBuild, [switch]$SkipUnitTests, [switch]$SkipBenchmarks,
    [switch]$UseCTest, [switch]$ForceConfigure, [switch]$FunctionalOnly, [switch]$BenchmarksOnly, [switch]$CleanGenerated,
    [string]$ExportRoot, [string]$ReferenceExportRoot
)
$ErrorActionPreference = 'Stop'
if ($FunctionalOnly -and $BenchmarksOnly) { throw 'Choose only one validation mode.' }
if ($BenchmarksOnly -and $SkipBenchmarks) { throw 'Conflicting benchmark options.' }
$repo = Split-Path -Parent $PSScriptRoot
$log = Join-Path $PSScriptRoot 'ValidationResults.log'
if ($CleanGenerated) { throw 'Use ClearValidationArtifacts.ps1 -Milestone M<number> after reviewing validation evidence.' }
$run = Join-Path $PSScriptRoot ('generated/' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0,8))
$script:passed = 0; $script:failed = 0; $script:expected = 0; $script:skipped = 0; $script:missing = 0; $script:measurements = @()
$start = Get-Date
Set-Content -LiteralPath $log -Value 'WoWAssetLibrary validation' -Encoding UTF8
function Log([string]$Message) { Add-Content -LiteralPath $log -Value $Message -Encoding UTF8; Write-Host $Message }
function Skip([string]$Name) { $script:skipped++; Log "[SKIP] $Name" }
function Missing([string]$Name) { $script:missing++; Log "[MISSING PREREQUISITE] $Name" }
function Check {
    param([string]$Name,[string]$Program,[string[]]$Arguments,[string]$ExpectedError,[string[]]$RequiredFiles=@(),[switch]$GoogleTest)
    $timer = [Diagnostics.Stopwatch]::StartNew()
    Log "`n=== $Name ==="
    Log ($Program + ' ' + ($Arguments -join ' | '))
    try {
        # Native stderr is captured as data, not a terminating PowerShell error.
        $ErrorActionPreference = 'Continue'
        $PSNativeCommandUseErrorActionPreference = $false
        $null = Get-Command $Program -CommandType Application -ErrorAction Stop
        $lines = @(& $Program @Arguments 2>&1 | ForEach-Object { $_.ToString() })
        $code = $LASTEXITCODE
        if ($lines.Count) { Log ($lines -join "`n") }
        if ($Name -like 'Benchmark run *' -and $code -eq 0) {
            $asset = ''
            foreach ($line in $lines) {
                if ($line -match '^Asset: (.+)$') { $asset = $Matches[1] }
                elseif ($line -match '^([A-Za-z0-9_]+),[^,]+,([0-9.eE+-]+),[^,]+,[^,]+$') {
                    $script:measurements += [pscustomobject]@{Asset=$asset; Operation=$Matches[1]; Median=[double]::Parse($Matches[2],[Globalization.CultureInfo]::InvariantCulture)}
                }
            }
            $lines | Set-Content -LiteralPath (Join-Path $run ($Name.Replace(' ','-')+'.csv')) -Encoding UTF8
        }
        Log "Exit code: $code"
        if ($ExpectedError) {
            if ($code -ne 0 -and ($lines -join "`n").Contains($ExpectedError)) { $script:expected++; Log "[EXPECTED FAILURE] $Name"; return }
            throw 'Expected specific rejection was not observed.'
        }
        if ($code -ne 0) { throw "Exit code $code" }
        if ($GoogleTest) {
            $total = @($lines | Where-Object { $_ -match '^\[==========\]\s+[1-9][0-9]* tests? from .* ran\.' })
            if (!$total.Count -or !($lines -match '^\[  PASSED  \]\s+[1-9][0-9]* tests?\.')) { throw 'No successful GoogleTest summary found.' }
            if ($lines -match '^\[  SKIPPED \]\s+[1-9]') { throw 'GoogleTest reported skipped tests.' }
        }
        foreach ($file in $RequiredFiles) { if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing output: $file" } }
        $script:passed++; Log "[PASS] $Name"
    } catch { $script:failed++; Log "[FAIL] ${Name}: $_" } finally { Log "Elapsed: $($timer.Elapsed)" }
}
function Hashes([string]$Root) {
    $base = (Resolve-Path -LiteralPath $Root).Path
    Get-ChildItem -LiteralPath $base -Recurse -File | Where-Object { $_.Extension -in '.obj','.mtl','.tga' } | ForEach-Object { $_.FullName.Substring($base.Length+1) + ' ' + (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash } | Sort-Object
}
function ComparePackage([string]$Old,[string]$New) {
    if (!(Test-Path -LiteralPath $Old) -or !(Test-Path -LiteralPath $New)) { Missing "Hash comparison: $Old / $New (missing reference or output)"; return }
    $a = @(Hashes $Old); $b = @(Hashes $New)
    if (!$a.Count -or !$b.Count) { $script:failed++; Log '[FAIL] Empty export package'; return }
    $diff = @(Compare-Object $a $b)
    if ($diff.Count) { $script:failed++; Log '[FAIL] Package hashes differ; investigate path-dependent text before classifying as regression'; Log ($diff | Out-String) }
    else { $script:passed++; Log "[PASS] Package hashes match: $Old" }
}
Push-Location $repo
try {
    New-Item -ItemType Directory -Path $run -Force | Out-Null
    if (!$ReferenceExportRoot) { $ReferenceExportRoot = Join-Path $PSScriptRoot 'references' }
    $metadata = Join-Path $ReferenceExportRoot 'baseline.txt'
    if (Test-Path -LiteralPath $metadata) { Log (Get-Content -LiteralPath $metadata -Raw) } else { Log 'Reference provenance not recorded; see README.' }
    if (!$ExportRoot) { $ExportRoot = Join-Path $repo 'resources/models/wow.export' }
    $ExportRoot = (Resolve-Path -LiteralPath $ExportRoot).Path
    Log "Started: $start`nRepository: $repo`nExport root: $ExportRoot`nArtifacts: $run"
    Check 'Git branch' 'git' @('branch','--show-current')
    Check 'Git commit' 'git' @('rev-parse','HEAD')
    Check 'Initial Git status' 'git' @('status','--short')
    foreach ($preset in @('x64-debug','x64-release')) {
        if ($FunctionalOnly -or $BenchmarksOnly -or $SkipBuild) { Skip "Build $preset" } else {
            $prior = $script:failed
            $cache = "out/build/$preset/CMakeCache.txt"
            if ($ForceConfigure -or !(Test-Path -LiteralPath $cache) -or !(Select-String -LiteralPath $cache -Pattern '^WOW_BUILD_INTEGRATION_TESTS:BOOL=ON$' -Quiet)) {
                Check "Configure $preset" 'cmake' @('--preset',$preset,'-DWOW_BUILD_INTEGRATION_TESTS=ON')
            } else { Log "Using existing configuration: $preset (build handles CMake regeneration)" }
            if ($script:failed -eq $prior) { Check "Build $preset" 'cmake' @('--build','--preset',$preset,'--parallel') }
            if ($script:failed -ne $prior) { throw 'Build failed; refusing to validate stale binaries.' }
        }
        if ($FunctionalOnly -or $BenchmarksOnly -or $SkipUnitTests) { Skip "Tests $preset" }
        elseif ($UseCTest) { Check "CTest $preset" 'ctest' @('--preset',$preset,'--output-on-failure','--no-tests=error') }
        else {
            foreach ($target in @('tests/wow_asset_tests.exe','tests/integration/wow_asset_integration_tests.exe')) {
                $exe = (Resolve-Path -LiteralPath "out/build/$preset/$target").Path
                Push-Location (Split-Path -Parent $exe)
                try { Check "$preset $target" $exe @('--gtest_brief=1','--gtest_filter=*','--gtest_repeat=1','--gtest_also_run_disabled_tests=0') -GoogleTest } finally { Pop-Location }
            }
        }
    }
    if (!$BenchmarksOnly) {
        $inspector = (Resolve-Path 'out/build/x64-release/tools/asset_inspector/wow_asset_inspector.exe').Path
        $models = @(
            @{Name='rock';Stem='world/kalimdor/desolace/passivedoodads/rocks/desolacerock01';Skin='desolacerock0100.skin'},
            @{Name='tree';Stem='world/azeroth/swamposorrow/passivedoodads/trees/swampsorrowcanopytree02';Skin='swampsorrowcanopytree0200.skin'},
            @{Name='statue';Stem='world/generic/orc/passivedoodads/altarofstormsstatues/altarofstormsstatue';Skin='altarofstormsstatue00.skin'},
            @{Name='waterfall';Stem='models/unknown/unk_exp00_7545265/7545265';Skin='754526500.skin'}
        )
        foreach ($model in $models) {
            $name = $model.Name; $stem = Join-Path $ExportRoot $model.Stem
            $m2 = "$stem.m2"; $manifest = "$stem.manifest.json"; $skin = Join-Path (Split-Path $m2) $model.Skin
            $dir = Join-Path $run $name; New-Item -ItemType Directory -Path $dir | Out-Null
            foreach ($file in @($m2,$manifest,$skin)) { if (!(Test-Path -LiteralPath $file -PathType Leaf)) { throw "Missing input: $file" } }
            Check "$name M2" $inspector @('--m2-inspect',$m2)
            Check "$name SKIN" $inspector @('--skin-inspect',$skin,$m2)
            Check "$name assembly" $inspector @('--model-inspect',$m2,$skin)
            $obj = Join-Path $dir 'geometry.obj'
            Check "$name geometry" $inspector @('--m2-export-obj',$m2,$skin,$obj) -RequiredFiles @($obj)
            Check "$name manifest" $inspector @('--manifest-inspect',$manifest,$ExportRoot)
            $textured = Join-Path $dir 'textured'
            if ($name -eq 'waterfall') {
                Check "$name textured" $inspector @('--model-export-obj',$m2,$manifest,$ExportRoot,$textured) -ExpectedError 'native rendering validation: Render batch 0: Native rendering configuration is not fully resolved'
                foreach ($i in 1..3) { $lod = Join-Path (Split-Path $m2) ('7545265_lod{0:D2}.skin' -f $i); Check "$name LOD$i" $inspector @('--skin-inspect',$lod,$m2) }
            } else {
                $base = [IO.Path]::GetFileNameWithoutExtension($m2)
                Check "$name textured" $inspector @('--model-export-obj',$m2,$manifest,$ExportRoot,$textured) -RequiredFiles @((Join-Path $textured "$base.obj"),(Join-Path $textured "$base.mtl"))
            }
        }
        if ($ReferenceExportRoot) {
            ComparePackage (Join-Path $ReferenceExportRoot 'statue') (Join-Path $run 'statue/textured')
            $old = Join-Path $ReferenceExportRoot 'waterfall_geometry.obj'; $new = Join-Path $run 'waterfall/geometry.obj'
            if ((Test-Path -LiteralPath $old) -and (Test-Path -LiteralPath $new)) {
                if ((Get-FileHash -LiteralPath $old).Hash -eq (Get-FileHash -LiteralPath $new).Hash) { $script:passed++; Log '[PASS] Waterfall geometry hash matches' } else { $script:failed++; Log '[FAIL] Waterfall geometry hash differs; review' }
            } else { Missing 'Waterfall hash comparison (missing reference or output)' }
        } else { Skip 'Reference export hashes (no reference root supplied)' }
        Log 'MANUAL REVIEW REQUIRED: compare native inspection records and Blender visuals against baseline.'
    } else { Skip 'Functional inspections and exports' }
    if ($FunctionalOnly -or $SkipBenchmarks) { Skip 'Benchmarks' } else {
        $bench = (Resolve-Path 'out/build/x64-release/tests/regression/wow_regression_benchmark.exe').Path
        foreach ($i in 1..5) { Check "Benchmark run $i of 5" $bench @($ExportRoot,(Join-Path $repo 'tests/regression/baselines')) }
    }
    if (!$FunctionalOnly -and !$SkipBenchmarks) {
        $groups = @($script:measurements | Group-Object Asset,Operation)
        if ($groups.Count -ne 12) { throw 'Expected 12 benchmark asset/operation groups.' }
        $summary = foreach ($group in $groups) {
            if ($group.Count -ne 5) { throw "Expected five medians for $($group.Name)" }
            $mean = ($group.Group.Median | Measure-Object -Average).Average
            $sum = 0.0
            foreach ($m in $group.Group.Median) { $sum += [math]::Pow($m-$mean,2) }
            [pscustomobject]@{Asset=$group.Group[0].Asset;Operation=$group.Group[0].Operation;MeanMedianMs=$mean;SampleStdDevMs=[math]::Sqrt($sum/4)}
        }
        $summary | Export-Csv -LiteralPath (Join-Path $run 'BenchmarkSummary.csv') -NoTypeInformation
        Log ($summary | Format-Table -AutoSize | Out-String)
    }
    Check 'Unstaged whitespace' 'git' @('diff','--check')
    Check 'Staged whitespace' 'git' @('diff','--cached','--check')
    Check 'Committed snapshots unchanged' 'git' @('diff','--exit-code','HEAD','--','tests/regression/baselines')
    Check 'Snapshot directory status' 'git' @('status','--short','--untracked-files=all','--','tests/regression/baselines')
    Check 'Final Git status' 'git' @('status','--short')
} catch { $script:failed++; Log "[FAIL] Validation aborted: $_" }
finally {
    Log "`n=== SUMMARY ===`nPassed: $script:passed`nExpected failures: $script:expected`nFailed: $script:failed`nIntentional skips: $script:skipped`nMissing prerequisites: $script:missing`nDuration: $((Get-Date)-$start)"
    if ($script:failed -or $script:missing) { Log 'Overall automated result: FAIL' } else { Log 'Overall automated result: PASS (executed checks only; review skipped and manual checks)' }
    Log "Log: $log`nArtifacts: $run"
    if (Test-Path -LiteralPath $run) { Copy-Item -LiteralPath $log -Destination (Join-Path $run 'ValidationResults.txt'); Get-Content -LiteralPath $log | Select-Object -Last 12 | Set-Content -LiteralPath (Join-Path $run 'Summary.txt') -Encoding UTF8 }
    Pop-Location
}
if ($script:failed -or $script:missing) { exit 1 }; exit 0
