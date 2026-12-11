[CmdletBinding(SupportsShouldProcess=$true)]
param([Parameter(Mandatory=$true)][ValidatePattern('^M[0-9]+$')][string]$Milestone)
$ErrorActionPreference = 'Stop'
$repo = (Resolve-Path -LiteralPath (Split-Path -Parent $PSScriptRoot)).Path
$parent = Split-Path -Parent $repo
$name = (Split-Path -Leaf $repo) + '_Condensed_' + $Milestone + '_' + (Get-Date -Format yyyyMMdd-HHmmss)
$stage = Join-Path $parent $name
$zip = "$stage.zip"
if ((Test-Path -LiteralPath $stage) -or (Test-Path -LiteralPath $zip)) { throw 'Archive destination already exists.' }
if (!$PSCmdlet.ShouldProcess($zip,'Create and verify condensed repository archive')) { return }
Add-Type -AssemblyName System.IO.Compression.FileSystem
Push-Location $repo
try {
    $branch = & git branch --show-current; if ($LASTEXITCODE) { throw 'Git branch failed' }
    $commit = & git rev-parse HEAD; if ($LASTEXITCODE) { throw 'Git commit failed' }
    $status = @(& git status --short --untracked-files=all); if ($LASTEXITCODE) { throw 'Git status failed' }
    # Include tracked and non-ignored untracked files, using working-tree bytes.
    $paths = @(& git -c core.quotepath=false ls-files --cached --others --exclude-standard | Sort-Object -Unique)
    if ($LASTEXITCODE) { throw 'Git inventory failed' }
    New-Item -ItemType Directory -Path $stage | Out-Null
    $inventory = @()
    foreach ($rel in $paths) {
        if ($rel -notmatch '^(include|src|tests|tools|docs|cmake)/' -and $rel -notmatch '^validation/[^/]+\.(ps1|md)$' -and $rel -notmatch '^validation/evidence/' -and $rel -ne 'validation/.gitignore' -and $rel -notmatch '^[^/]+$') { continue }
        if ($rel -match '(^|/)(\.git|\.vs|out|build|_deps|generated|references)(/|$)' -or $rel -match '\.(exe|dll|obj|pdb|lib|zip|log|user)$') { continue }
        if ($rel -notmatch '/' -and $rel -notmatch '^(CMakeLists\.txt|CMakePresets\.json|README.*|LICENSE.*|NOTICE.*|\.gitignore|\.gitattributes|\.editorconfig|\.clang-format|\.clang-tidy|vcpkg\.json|vcpkg-configuration\.json)$') { continue }
        $source = Join-Path $repo $rel
        if (!(Test-Path -LiteralPath $source -PathType Leaf)) { continue }
        $item = Get-Item -LiteralPath $source -Force
        $ancestor = $item
        while ($ancestor -and $ancestor.FullName -ne $repo) {
            if ($ancestor.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Linked source: $rel" }
            if ($ancestor -is [IO.FileInfo]) { $ancestor = $ancestor.Directory } else { $ancestor = $ancestor.Parent }
        }
        $dest = Join-Path $stage $rel
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dest) | Out-Null
        Copy-Item -LiteralPath $source -Destination $dest
        $inventory += [pscustomobject]@{Path=$rel; SHA256=(Get-FileHash -LiteralPath $dest).Hash}
    }
    foreach ($required in @('CMakeLists.txt','include','src','tests','docs','validation')) {
        if (!(Test-Path -LiteralPath (Join-Path $stage $required))) { throw "Missing archive component: $required" }
    }
    @{Milestone=$Milestone; Created=(Get-Date -Format o); Branch=$branch; Commit=$commit; Dirty=($status.Count -gt 0); Status=$status; Files=$inventory} | ConvertTo-Json -Depth 5 | Set-Content -LiteralPath (Join-Path $stage 'ArchiveManifest.json') -Encoding UTF8
    [IO.Compression.ZipFile]::CreateFromDirectory($stage,$zip,[IO.Compression.CompressionLevel]::Optimal,$true)
    $archive = [IO.Compression.ZipFile]::OpenRead($zip)
    try {
        $files = @(Get-ChildItem -LiteralPath $stage -Recurse -Force -File)
        if (@($archive.Entries | Where-Object { $_.Name }).Count -ne $files.Count) { throw 'ZIP file count mismatch' }
        foreach ($file in $files) {
            $entryName = $name + '/' + $file.FullName.Substring($stage.Length+1).Replace('\','/')
            $entry = $archive.GetEntry($entryName)
            if (!$entry) { throw "Missing ZIP entry: $entryName" }
            $stream = $entry.Open(); $sha = [Security.Cryptography.SHA256]::Create()
            try { $hash = [BitConverter]::ToString($sha.ComputeHash($stream)).Replace('-','') } finally { $stream.Dispose(); $sha.Dispose() }
            if ($hash -ne (Get-FileHash -LiteralPath $file.FullName).Hash) { throw "ZIP hash mismatch: $entryName" }
        }
    } finally { $archive.Dispose() }
    Remove-Item -LiteralPath $stage -Recurse -Force
    Write-Host "Verified archive: $zip ($($files.Count) files, $((Get-Item -LiteralPath $zip).Length) bytes)"
} finally { Pop-Location }
