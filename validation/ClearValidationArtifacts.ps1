[CmdletBinding(SupportsShouldProcess=$true)]
param([Parameter(Mandatory=$true)][ValidatePattern('^M[0-9]+$')][string]$Milestone,
      [string[]]$AllowLegacyRun = @(),
      [switch]$AllowNoBenchmarks)
$ErrorActionPreference = 'Stop'
# Run only after validation has stopped. Never touch references or native inputs.
function Inventory([string]$Path) {
    if (!(Test-Path -LiteralPath $Path)) { return }
    $item = Get-Item -LiteralPath $Path -Force
    if ($item.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Linked path: $Path" }
    if ($item.PSIsContainer) {
        foreach ($child in Get-ChildItem -LiteralPath $Path -Force) { Inventory $child.FullName }
    } else { $item }
}
$generated = Join-Path $PSScriptRoot 'generated'
$log = Join-Path $PSScriptRoot 'ValidationResults.log'
$root = Join-Path $PSScriptRoot 'evidence'
$milestoneRoot = Join-Path $root $Milestone
foreach ($dir in @($generated,$root,$milestoneRoot)) {
    if (Test-Path -LiteralPath $dir) {
        $item = Get-Item -LiteralPath $dir -Force
        if (!$item.PSIsContainer -or ($item.Attributes -band [IO.FileAttributes]::ReparsePoint)) { throw "Unsafe directory: $dir" }
    }
}
if (Test-Path -LiteralPath $log -PathType Container) { throw 'Unexpected log directory.' }
$files = @(Inventory $generated) + @(Inventory $log)
if (!$files.Count) { Write-Host 'No disposable validation files found.'; return }
if (!(Test-Path -LiteralPath $log -PathType Leaf)) { throw 'Latest validation log missing; cleanup refused.' }
$latest = Get-Content -LiteralPath $log -Raw
if ($latest -notmatch '(?m)^Overall automated result: PASS' -or $latest -notmatch '(?m)^Failed: 0\s*$' -or $latest -notmatch '(?m)^Missing prerequisites: 0\s*$') { throw 'Latest validation is incomplete or unsuccessful; cleanup refused.' }
$plan = @()
$runRecords = @()
foreach ($name in $AllowLegacyRun) {
    if ($name -notmatch '^\d{8}-\d{6}-[0-9a-f]{8}$') { throw "Invalid legacy run name: $name" }
    if (!(Test-Path -LiteralPath (Join-Path $generated $name) -PathType Container)) { throw "Legacy run not found: $name" }
}
foreach ($run in @(Get-ChildItem -LiteralPath $generated -Directory -Force -ErrorAction SilentlyContinue)) {
    $summary = Join-Path $run.FullName 'Summary.txt'
    $runStatus = 'Passed'
    if (!(Test-Path -LiteralPath $summary -PathType Leaf)) {
        if ($run.Name -notin $AllowLegacyRun) { throw "Incomplete run: $($run.Name). Review before explicitly allowing a legacy run." }
        $runStatus = 'LegacyUnverified'
        Write-Warning "Explicitly approved legacy run without summary: $($run.Name)"
    } else {
        $content = Get-Content -LiteralPath $summary -Raw
        if ($content -notmatch '(?m)^Overall automated result: PASS' -or $content -match '(?m)^Failed: [1-9]\d*' -or $content -match '(?m)^Missing prerequisites: [1-9]\d*') { throw "Unresolved failed run: $($run.Name). Retain for diagnosis or manually archive reviewed failed runs before retrying." }
    }
    $runRecords += [pscustomobject]@{Run=$run.Name;Status=$runStatus}
    $raw = @(Get-ChildItem -LiteralPath $run.FullName -File -Filter 'Benchmark-run-*-of-5.csv')
    $csv = Join-Path $run.FullName 'BenchmarkSummary.csv'
    if ($raw.Count -or (Test-Path -LiteralPath $csv)) {
        if ($raw.Count -ne 5 -or !(Test-Path -LiteralPath $csv -PathType Leaf)) { throw "Incomplete benchmark: $($run.Name)" }
        foreach ($i in 1..5) { if (!(Test-Path -LiteralPath (Join-Path $run.FullName "Benchmark-run-$i-of-5.csv") -PathType Leaf)) { throw "Missing benchmark $i" } }
        if (@(Import-Csv -LiteralPath $csv).Count -ne 12) { throw "Invalid benchmark summary: $csv" }
    }
    if ($runStatus -eq 'LegacyUnverified') {
        # Preserve the entire explicitly approved legacy run; its evidence layout is unknown.
        foreach ($file in @(Inventory $run.FullName)) {
            $relative = $file.FullName.Substring($run.FullName.Length + 1).Replace('\','/')
            $plan += [pscustomobject]@{Source=$file.FullName;Path=('runs/'+$run.Name+'/'+$relative);SHA256=(Get-FileHash -LiteralPath $file.FullName).Hash}
        }
        continue
    }
    foreach ($file in @(Get-ChildItem -LiteralPath $run.FullName -File | Where-Object { $_.Name -in @('Summary.txt','BenchmarkSummary.csv','ValidationResults.txt') -or $_.Name -like 'Benchmark-run-*-of-5.csv' })) {
        $plan += [pscustomobject]@{Source=$file.FullName; Path=('runs/'+$run.Name+'/'+$file.Name); SHA256=(Get-FileHash -LiteralPath $file.FullName).Hash}
    }
}
if (!($plan | Where-Object { $_.Path -like '*/BenchmarkSummary.csv' })) {
    if (!$AllowNoBenchmarks) { throw 'No complete benchmark evidence found; use -AllowNoBenchmarks only after reviewing the intentional benchmark deferral.' }
    Write-Warning 'Benchmark evidence requirement explicitly waived; correctness evidence is still required.'
}
$plan += [pscustomobject]@{Source=$log;Path='LatestValidation.log';SHA256=(Get-FileHash -LiteralPath $log).Hash}
# Preserve the latest complete log for test counts, hash checks and provenance.
$batch = (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0,8)
$dest = Join-Path $milestoneRoot $batch
$bytes = ($files | Measure-Object Length -Sum).Sum
Write-Host "Preserve $($plan.Count) evidence files; disposable bytes: $bytes"
if (!$PSCmdlet.ShouldProcess($dest,'Preserve and verify evidence, then remove generated outputs and latest log')) { return }
$repo = Split-Path -Parent $PSScriptRoot
$commit = & git -C $repo rev-parse HEAD; if ($LASTEXITCODE) { throw 'Git commit lookup failed.' }
$status = @(& git -C $repo status --short --untracked-files=all); if ($LASTEXITCODE) { throw 'Git status failed.' }
New-Item -ItemType Directory -Path $dest -Force | Out-Null
foreach ($entry in $plan) {
    $target = Join-Path $dest $entry.Path
    New-Item -ItemType Directory -Path (Split-Path -Parent $target) -Force | Out-Null
    Copy-Item -LiteralPath $entry.Source -Destination $target
    if ((Get-FileHash -LiteralPath $target).Hash -ne $entry.SHA256) { throw "Evidence verification failed: $target" }
}
# Use .txt so the existing archive's log exclusion does not drop this evidence.
Rename-Item -LiteralPath (Join-Path $dest 'LatestValidation.log') -NewName 'LatestValidation.txt'
$plan[-1].Path = 'LatestValidation.txt'
$manifest = @{Milestone=$Milestone;PreservedAt=(Get-Date -Format o);CleanupHead=$commit;CleanupGitStatus=$status;Note='Cleanup HEAD is not necessarily the tested revision. Older runs may lack individual provenance.';BenchmarkWaiver=[bool]$AllowNoBenchmarks;Runs=$runRecords;Files=@($plan | Select-Object Path,SHA256)}
$manifestPath = Join-Path $dest 'EvidenceManifest.json'
$manifest | ConvertTo-Json -Depth 6 | Set-Content -LiteralPath $manifestPath -Encoding UTF8
$verified = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
foreach ($entry in $verified.Files) { if ((Get-FileHash -LiteralPath (Join-Path $dest $entry.Path)).Hash -ne $entry.SHA256) { throw 'Manifest verification failed.' } }
foreach ($entry in $plan) { if ((Get-FileHash -LiteralPath $entry.Source).Hash -ne $entry.SHA256) { throw 'Source changed during preservation; cleanup refused.' } }
foreach ($path in @($generated,$log)) { if (Test-Path -LiteralPath $path) { Remove-Item -LiteralPath $path -Recurse -Force } }
Write-Host "Verified evidence: $dest"
Write-Host "Removed $bytes bytes of disposable files (before accounting for retained evidence)."
