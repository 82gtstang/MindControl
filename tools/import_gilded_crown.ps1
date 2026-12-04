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
& $python $paint $characters $referenceImages
if ($LASTEXITCODE -ne 0) { throw "Gilded Crown character texture pass failed with exit code $LASTEXITCODE" }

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
