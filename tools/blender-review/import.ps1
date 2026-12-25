param([Parameter(Mandatory=$true)][ValidateSet('ReviewBatch-2026-12-25','ReviewProps-2026-12-25')][string]$Batch)
$ErrorActionPreference = 'Stop'
if ($env:COMPUTERNAME -ne 'MSI') { throw 'Expected MSI runner' }
$candidates = @(Get-ChildItem 'C:\Program Files\Blender Foundation' -Filter blender.exe -Recurse -ErrorAction SilentlyContinue | Select-Object -ExpandProperty FullName)
$command = Get-Command blender.exe -ErrorAction SilentlyContinue
if ($command) { $candidates += $command.Source }
$valid = @()
foreach ($candidate in ($candidates | Select-Object -Unique)) {
    $line = (& $candidate --version 2>&1 | Select-Object -First 1)
    if ($line -match '^Blender\s+(\d+)\.(\d+)') {
        $valid += [pscustomobject]@{ Path=$candidate; Major=[int]$Matches[1]; Minor=[int]$Matches[2] }
    }
}
$blender = $valid | Sort-Object Major,Minor -Descending | Select-Object -First 1 -ExpandProperty Path
if (!$blender) { throw 'Blender not found on MSI' }
$source = Join-Path 'D:\3D\MindControl-Exterior' $Batch
$dest = Join-Path 'D:\3D\MindControl-Blender' $Batch
$report = Join-Path $env:GITHUB_WORKSPACE 'blender-report.json'
& $blender -b -t 2 --python-exit-code 1 --python 'tools/blender-review/import_review.py' -- "$source" "$dest" "$report"
if ($LASTEXITCODE -ne 0) { throw "Blender import failed ($LASTEXITCODE)" }
