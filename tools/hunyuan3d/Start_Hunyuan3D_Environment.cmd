@echo off
rem Hunyuan3D-specific environment. Does not modify the system PATH or other projects.
set "HYROOT=D:\3D\Hunyuan3D2_WinPortable"
set "CUDA_HOME=C:\Program Files\NVIDIA GPU Computing Toolkit\CUDA\v12.6"
set "CUDA_PATH=%CUDA_HOME%"
set "HF_HOME=D:\3D\huggingface"
set "HF_HUB_CACHE=%HF_HOME%\hub"
set "HUGGINGFACE_HUB_CACHE=%HF_HUB_CACHE%"
set "TORCH_HOME=D:\3D\TorchCache"
set "TORCH_CUDA_ARCH_LIST=6.1"
set "MAX_JOBS=1"
set "VCVARS=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Auxiliary\Build\vcvarsall.bat"
if not exist "%VCVARS%" goto :missing
if not exist "%CUDA_HOME%\bin\nvcc.exe" goto :missing
if not exist "%HYROOT%\python_standalone\python.exe" goto :missing
call "%VCVARS%" x64 -vcvars_ver=14.39
if errorlevel 1 goto :failed
set "PATH=%CUDA_HOME%\bin;%PATH%"
where cl
if errorlevel 1 goto :failed
where nvcc
if errorlevel 1 goto :failed
nvcc --version
if errorlevel 1 goto :failed
cd /d "%HYROOT%"
echo.
echo Hunyuan3D environment loaded. Start the launcher from this prompt.
echo Use this file again after a reboot. Settings apply to this prompt and its child processes.
echo.
cmd /k
exit /b
:missing
echo ERROR: A configured installation path was not found.
echo Check these paths:
echo %VCVARS%
echo %CUDA_HOME%\bin\nvcc.exe
echo %HYROOT%\python_standalone\python.exe
pause
exit /b 1
:failed
echo ERROR: Compiler or CUDA setup failed. Review the messages above.
pause
exit /b 1
