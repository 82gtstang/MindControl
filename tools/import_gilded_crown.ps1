$ErrorActionPreference = 'Stop'
$blender = Get-ChildItem 'C:\Program Files\Blender Foundation' -Filter blender.exe -Recurse |
  Sort-Object FullName -Descending | Select-Object -First 1
if (!$blender) { throw 'Blender is required to prepare the Gilded Crown meshes.' }

$source = Join-Path $env:RUNNER_TEMP "GildedCrown-$env:GITHUB_RUN_ID-$env:GITHUB_RUN_ATTEMPT"
$env:GILDED_CROWN_PREPARED_DIR = Join-Path $source 'prepared'
# Rebuild architecture from the checked-out source, not a stale historical props artifact.
$freshProps = Join-Path $source 'fresh-props'
$propGenerator = Join-Path $env:GITHUB_WORKSPACE 'tools\build_gilded_crown_props.py'
& $blender.FullName -b -t 2 --python-exit-code 1 --python $propGenerator -- $freshProps
if ($LASTEXITCODE -ne 0 -or !(Test-Path (Join-Path $freshProps 'Gilded_Crown_Props.glb'))) {
  throw 'Fresh Gilded Crown architectural model generation failed'
}
$props = Join-Path $source 'props'
if (Test-Path -LiteralPath $props) { Remove-Item -LiteralPath $props -Recurse -Force }
Move-Item -LiteralPath $freshProps -Destination $props
$characters = Join-Path $source 'characters'
$referenceImages = Join-Path $env:GITHUB_WORKSPACE 'assets\pub3d\character-references.json'
$paint = Join-Path $env:GITHUB_WORKSPACE 'tools\paint_gilded_crown.py'
$python = Join-Path $env:LOCALAPPDATA 'Ocean3D\venv\Scripts\python.exe'
if (!(Test-Path -LiteralPath $python)) { throw 'The Ocean3D Python environment is required for the character texture pass.' }
$env:OPENBLAS_NUM_THREADS = '1'
if ($env:GILDED_CROWN_NATIVE_TEXTURES -eq '1') {
  # The landmark coordinates in the old painter are specific to the old meshes.
  # Preserve Hunyuan3D's embedded textures; reject missing or duplicated models.
  $expected = @('Bartender','Borin','Elira','Kellan','Raven','Thorn')
  $files = @(Get-ChildItem -LiteralPath $characters -Recurse -File -Filter '*.glb')
  if ($files.Count -ne $expected.Count) { throw "Expected exactly six new GLBs; found $($files.Count)" }
  $hashes = @()
  foreach ($name in $expected) {
    $match = @($files | Where-Object { $_.BaseName -ceq $name })
    if ($match.Count -ne 1) { throw "Expected one Hunyuan3D GLB for $name" }
    $hashes += (Get-FileHash -LiteralPath $match[0].FullName -Algorithm SHA256).Hash
    Write-Host "HUNYUAN3D_SOURCE $name $($hashes[-1])"
  }
  if (@($hashes | Sort-Object -Unique).Count -ne 6) { throw 'Duplicate Hunyuan3D character meshes' }
} else {
  & $python $paint $characters $referenceImages
  if ($LASTEXITCODE -ne 0) { throw "Gilded Crown character texture pass failed with exit code $LASTEXITCODE" }
}

$refHash = (Get-FileHash -Algorithm SHA256 -LiteralPath 'assets\pub3d\Tankard.jpg').Hash.ToLowerInvariant()
$cupDir = $env:MC_CUP_INPUT
if (!$cupDir) {
  # Standalone pub import also requires a verified model.
  & 'D:\3D\Hunyuan3D2_WinPortable\python_standalone\python.exe' -s -u tools\render_tankard.py
  if ($LASTEXITCODE) { throw 'Tankard generation failed' }
  $cupDir = "D:\3D\MindControl-Exterior\Tankard\$refHash"
}
$env:MINDCONTROL_HD_TANKARD_GLB = Join-Path $cupDir 'Tankard.glb'
$record = Get-Content -LiteralPath (Join-Path $cupDir 'generation.json') -Raw | ConvertFrom-Json
$digest = (Get-FileHash -Algorithm SHA256 -LiteralPath $env:MINDCONTROL_HD_TANKARD_GLB).Hash
if ($record.reference -ne $refHash -or $record.sha256 -ne $digest) { throw 'Tankard handoff failed integrity check' }
Write-Host "Verified tankard handoff $digest"
$prepare = Join-Path $env:GITHUB_WORKSPACE 'tools\prepare_gilded_crown.py'
& $blender.FullName -b -t 2 --python-exit-code 1 --python $prepare -- $source $env:GILDED_CROWN_PREPARED_DIR
if ($LASTEXITCODE -ne 0) { throw "Gilded Crown preparation failed with exit code $LASTEXITCODE" }

$editor = Join-Path $env:UE_ROOT 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = Join-Path $env:GITHUB_WORKSPACE 'unreal\MindControl.uproject'
$script = Join-Path $env:GITHUB_WORKSPACE 'tools\import_gilded_crown.py'
$log = Join-Path $env:RUNNER_TEMP 'GildedCrownImport.log'
Remove-Item $log -Force -ErrorAction SilentlyContinue
$arguments = @(('"{0}"' -f $project), ('-ExecutePythonScript="{0}"' -f $script), '-unattended', '-nop4', '-nosplash', '-nullrhi', ('-abslog="{0}"' -f $log))
$process = Start-Process -FilePath $editor -ArgumentList $arguments -PassThru
# Wait for Unreal itself; Android tooling can leave a child process running.
$process.WaitForExit()
if (Test-Path $log) {
  Get-Content $log | Where-Object { $_ -match 'GILDED_CROWN|LogPython: Error|Assertion failed' } | Select-Object -Last 80
}
if ($process.ExitCode -ne 0 -or !(Test-Path $log) -or !(Select-String -Path $log -Pattern 'GILDED_CROWN_IMPORT_COMPLETE 7' -Quiet)) {
  throw "Gilded Crown import failed validation with editor exit code $($process.ExitCode)"
}

# The completion marker alone previously allowed builds with missing barmaids.
foreach ($name in @('StoneWall','BarrelsAndCrate','Planters','Window','Lantern','Banner','Tankard')) {
  if (!(Select-String -LiteralPath $log -Pattern "GILDED_CROWN_HD_IMPORTED $name " -Quiet)) {
    throw "Required HD pub exterior asset missing from import: $name"
  }
}
foreach ($name in @('BarmaidDark','BarmaidBlonde')) {
  if (!(Select-String -LiteralPath $log -Pattern "GILDED_CROWN_BARMAID_IMPORTED $name 5" -Quiet)) {
    throw "Required barmaid mesh or animation missing: $name"
  }
}

foreach ($marker in @('CROWN_KIT_IMPORTED KitDark','CROWN_KIT_IMPORTED KitBlonde','CROWN_ALE_SURFACE ')) {
  if (!(Select-String -LiteralPath $log -Pattern $marker -Quiet)) { throw "Missing Crown service asset: $marker" }
  Write-Host "Verified $marker"
}
