$ErrorActionPreference = 'Stop'
$root = 'D:\3D\MindControl-AssetInbox'
$pack = 'D:\3D\MindControl_Shop_Signs.zip'
$expected = @('Sign_Pub.glb','Sign_Inn.glb','Sign_GeneralStore.glb','Sign_Guild.glb','Sign_Armory.glb','Sign_Blacksmith.glb','Sign_Sorcerer.glb')
Add-Type -AssemblyName System.IO.Compression.FileSystem
function Test-Pack([string]$Path) {
  if (!(Test-Path -LiteralPath $Path)) { return $false }
  $archive = [IO.Compression.ZipFile]::OpenRead($Path)
  try {
    if ($archive.Entries.Count -ne 7) { return $false }
    foreach ($name in $expected) {
      $entry = $archive.GetEntry($name)
      if (!$entry -or $entry.Length -lt 100000) { return $false }
    }
    return $true
  } finally { $archive.Dispose() }
}
if (Test-Pack $pack) {
  Write-Host "SHOP_SIGN_PACK_READY existing verified seven-entry ZIP $pack"
  exit 0
}
$native = 'D:\3D\MindControl-Exterior\Sign512-47662984463-3\exterior\Sign\Sign.glb'
$reference = 'D:\3D\MindControl-Exterior\Sign512-47662984463-3\references\Sign.png'
if (!(Test-Path -LiteralPath $native) -or !(Test-Path -LiteralPath $reference)) { throw 'Original native 512 sign or reference is missing' }
New-Item -ItemType Directory -Force $root | Out-Null
$work = Join-Path $root "rebuild-$env:GITHUB_RUN_ID-$env:GITHUB_RUN_ATTEMPT"
New-Item -ItemType Directory -Force $work | Out-Null
$env:TEMP = $work
$env:TMP = $work
$env:PIP_CACHE_DIR = Join-Path $root 'pip-cache'
$env:NUMBA_CACHE_DIR = Join-Path $root 'numba-cache'
$env:OPENBLAS_NUM_THREADS = '1'
$env:OMP_NUM_THREADS = '2'
$base = Join-Path $env:LOCALAPPDATA 'Ocean3D\venv\Scripts\python.exe'
if (!(Test-Path -LiteralPath $base)) { $base = 'D:\3D\Hunyuan3D2_WinPortable\python_standalone\python.exe' }
$venv = Join-Path $root 'sign-cpu-venv'
$python = Join-Path $venv 'Scripts\python.exe'
if (!(Test-Path -LiteralPath $python)) {
  & $base -m venv $venv
  if ($LASTEXITCODE -ne 0) { throw 'Cannot create isolated sign Python environment' }
}
& $python -m pip install --disable-pip-version-check --only-binary=:all: 'numpy>=1.26,<2.4' 'Pillow>=10,<13' 'opencv-python-headless>=4.9,<5' 'trimesh>=4.4,<5' 'scipy>=1.12,<2' 'numba>=0.60,<0.66' 'matplotlib>=3.8,<4'
if ($LASTEXITCODE -ne 0) { throw 'CPU sign dependencies unavailable' }
$target = Join-Path $work 'MindControl_Shop_Signs.zip'
& $python -u (Join-Path $PSScriptRoot 'rebuild_shop_signs.py') $native $reference $work $target
if ($LASTEXITCODE -ne 0 -or !(Test-Pack $target)) { throw 'Shop sign reconstruction failed' }
if (Test-Path -LiteralPath $pack) {
  $backup = Join-Path $root ("previous-signs-$env:GITHUB_RUN_ID-$env:GITHUB_RUN_ATTEMPT.zip")
  [IO.File]::Replace($target,$pack,$backup)
} else { [IO.File]::Move($target,$pack) }
Write-Host ("SHOP_SIGN_PACK_INSTALLED {0} {1}" -f $pack,(Get-FileHash -LiteralPath $pack -Algorithm SHA256).Hash)
