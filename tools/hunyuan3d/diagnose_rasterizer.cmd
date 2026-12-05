@echo off
setlocal
set "HYROOT=D:\3D\Hunyuan3D2_WinPortable"
set "PY=%HYROOT%\python_standalone\python.exe"
set "CUDA_HOME=C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.6"
set "CUDA_PATH=%CUDA_HOME%"
set "HF_HOME=D:\3D\huggingface"
set "HF_HUB_CACHE=%HF_HOME%\hub"
set "HUGGINGFACE_HUB_CACHE=%HF_HUB_CACHE%"
set "TORCH_HOME=D:\3D\TorchCache"
set "TORCH_CUDA_ARCH_LIST=6.1"
set "MAX_JOBS=1"
set "VCVARS=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat"
set "TEMP=%MC_DIAG%\temp"
set "TMP=%TEMP%"
if not exist "%TEMP%" mkdir "%TEMP%"
set "TORCH_EXTENSIONS_DIR=%MC_DIAG%\torch_extensions"
call "%VCVARS%" x64 -vcvars_ver=14.39
if errorlevel 1 exit /b 1
set "PATH=%CUDA_HOME%\bin;%PATH%"
set "DISTUTILS_USE_SDK=1"
set "MSSdk=1"
where cl
if errorlevel 1 exit /b 1
where nvcc
if errorlevel 1 exit /b 1
cl /Bv
nvcc --version
"%PY%" -c "import sys,torch; print('Python:',sys.version); print('Torch:',torch.__version__,'CUDA:',torch.version.cuda); print('CUDA available:',torch.cuda.is_available()); print('Compiled architectures:',torch.cuda.get_arch_list()); print('GPU:',torch.cuda.get_device_name(0) if torch.cuda.is_available() else 'none')"
if errorlevel 1 exit /b 1
"%PY%" -c "import torch; import custom_rasterizer; import custom_rasterizer_kernel; print('EXISTING RASTERIZER IMPORT OK')"
if errorlevel 1 echo Existing rasterizer import failed; continuing with wheel build.
cd /d "%MC_RASTERIZER%"
if errorlevel 1 exit /b 1
"%PY%" -m pip wheel . --no-deps --no-build-isolation --no-index --wheel-dir "%MC_DIAG%\wheels" -v
if errorlevel 1 exit /b 1
for %%W in ("%MC_DIAG%\wheels\custom_rasterizer-*.whl") do (
  if not exist "%%~fW" exit /b 1
  echo WHEEL BUILD SUCCESS: %%~nxW
  "%PY%" -m pip install --no-deps --no-index --force-reinstall "%%~fW"
  if errorlevel 1 exit /b 1
)
"%PY%" -c "import torch; import custom_rasterizer; import custom_rasterizer_kernel; print('RASTERIZER IMPORT SUCCESS')"
exit /b %errorlevel%
