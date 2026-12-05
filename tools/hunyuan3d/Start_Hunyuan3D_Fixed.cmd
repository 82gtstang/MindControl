@echo off
setlocal
set "HYROOT=D:\3D\Hunyuan3D2_WinPortable"
set "CUDA_HOME=C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.6"
set "CUDA_PATH=%CUDA_HOME%"
set "HF_HOME=D:\3D\huggingface"
set "HF_HUB_CACHE=%HF_HOME%\hub"
set "HUGGINGFACE_HUB_CACHE=%HF_HUB_CACHE%"
set "TORCH_HOME=D:\3D\TorchCache"
set "TORCH_CUDA_ARCH_LIST=6.1"
set "MAX_JOBS=1"
call "C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat" x64 -vcvars_ver=14.39
if errorlevel 1 goto :failed
set "PATH=%CUDA_HOME%\bin;%HYROOT%\python_standalone\Scripts;%PATH%"
set "DISTUTILS_USE_SDK=1"
set "MSSdk=1"
cd /d "%HYROOT%"
if errorlevel 1 goto :failed
"%HYROOT%\python_standalone\python.exe" "%HYROOT%\WinScripts-GUI\py\launcher.en.py"
if errorlevel 1 goto :failed
exit /b 0
:failed
echo Hunyuan3D startup failed. See output above.
pause
exit /b 1
