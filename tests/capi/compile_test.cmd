@echo off
setlocal
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
for /f "usebackq tokens=*" %%i in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VS=%%i"
if not defined VS (
  echo vswhere: Visual Studio C++ tools not found
  exit /b 1
)
call "%VS%\VC\Auxiliary\Build\vcvars64.bat" >nul
cl /nologo /std:c11 "%~dp0test_types.c" /I "%~dp0..\..\include" /c /Fo"%~dp0test_types.obj"
set RC=%ERRORLEVEL%
del "%~dp0test_types.obj" >nul 2>&1
exit /b %RC%
