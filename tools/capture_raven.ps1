# Optional viewport capture. Run after all imports using the project's Win64 editor.
$ErrorActionPreference = 'Stop'
$editor = Join-Path $env:UE_ROOT 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = Join-Path $env:GITHUB_WORKSPACE 'unreal\MindControl.uproject'
$saved = Join-Path $env:GITHUB_WORKSPACE 'unreal\Saved\RavenPhotos'
$log = Join-Path $env:RUNNER_TEMP "RavenPhotos-$env:GITHUB_RUN_ID-$env:GITHUB_RUN_ATTEMPT.log"
$prefix = "$env:GITHUB_RUN_ID-$env:GITHUB_RUN_ATTEMPT"
if ($prefix -notmatch '^\d+-\d+$') { throw 'Capture needs a unique workflow run and attempt.' }
foreach ($part in @('Floor03','Floor04','Floor12','Hall')) {
    $path = Join-Path $env:GITHUB_WORKSPACE "unreal\Content\CrownHall\$part.bin"
    if (!(Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing $path" }
}
New-Item -ItemType Directory -Path $saved -Force | Out-Null
$argsUE = @(
    ('"{0}"' -f $project)
    '-game'
    ('-UserDir="{0}"' -f (Join-Path $env:RUNNER_TEMP "RavenPhotoProfile-$prefix"))
    '-RavenPhotos'
    "-RavenCaptureId=$prefix"
    '-RenderOffscreen'
    '-windowed'
    '-ResX=1600'
    '-ResY=900'
    '-ForceRes'
    '-unattended'
    '-nosound'
    '-nosplash'
    '-noP4'
    '-NoScreenMessages'
    '-NoXGEShaderCompile'
    ('-abslog="{0}"' -f $log)
)
$process = Start-Process -FilePath $editor -ArgumentList $argsUE -PassThru
try {
    if (!$process.WaitForExit(720000)) {
        # Only terminate the isolated photo process started by this script.
        if (!$process.HasExited) { $process.Kill(); $process.WaitForExit(15000) | Out-Null }
        throw 'Timed out waiting for the Ravenhollow viewport.'
    }
    if ($process.ExitCode -ne 0) { throw "Viewport process exited with code $($process.ExitCode)." }
} finally {
    if (Test-Path -LiteralPath $log) {
        Select-String -LiteralPath $log -Pattern 'RavenPhotos','Options:','Menu picture','Skipping scenery','Failed to compile Material','Fatal error:' | Select-Object -Last 28 | ForEach-Object { Write-Host $_.Line }
    }
    $process.Dispose()
}
$shots = @(Get-ChildItem -LiteralPath $saved -File -Filter "$prefix-*.png")
if ($shots.Count -eq 0) { throw "No game viewport PNGs found in $saved." }
Add-Type -AssemblyName System.Drawing
foreach ($shot in $shots) {
    $image = [System.Drawing.Bitmap]::new($shot.FullName)
    try {
        if ($image.Width -lt 640 -or $image.Height -lt 360) { throw "Unexpected size for $($shot.Name)." }
        $lo = 255
        $hi = 0
        for ($y=5; $y -lt $image.Height; $y+=12) {
            for ($x=5; $x -lt $image.Width; $x+=12) {
                $value = $image.GetPixel($x,$y)
                $luma = ($value.R*3 + $value.G*6 + $value.B)/10.0
                if ($luma -lt $lo) { $lo = $luma }
                if ($luma -gt $hi) { $hi = $luma }
            }
        }
        if (($hi-$lo) -lt 12) { throw "Blank viewport in $($shot.Name)." }
        Write-Host "$($shot.Name) $($image.Width)x$($image.Height) $($shot.Length) bytes"
    } finally {
        $image.Dispose()
    }
}
if ($shots.Count -ne 20) { throw "Captured $($shots.Count) of 20 requested views." }
