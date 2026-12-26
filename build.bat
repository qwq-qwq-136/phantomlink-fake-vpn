@echo off
setlocal
cd /d "%~dp0"
set "OUT=build"
if not exist "%OUT%" mkdir "%OUT%"

rem If not already inside a VS developer prompt, try to locate VC via vswhere.
where cl >nul 2>nul
if errorlevel 1 (
  set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
  if exist "%VSWHERE%" (
    for /f "usebackq delims=" %%i in (`"%VSWHERE%" -latest -property installationPath`) do set "VSROOT=%%i"
  )
  if defined VSROOT (
    if exist "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" call "%VSROOT%\VC\Auxiliary\Build\vcvars64.bat" >nul
  )
)

where cl >nul 2>nul
if errorlevel 1 (
  echo [ERROR] Microsoft C++ compiler ^(cl.exe^) not found.
  echo Please run this from "Developer Command Prompt for VS", or install the
  echo "Desktop development with C++" workload.
  exit /b 1
)

rc /nologo /fo "%OUT%\app.res" app.rc
if errorlevel 1 (
  echo [ERROR] resource compile failed
  exit /b 1
)

cl /nologo /EHsc /O2 /MT /utf-8 /std:c++14 /W3 ^
   /Fe:"%OUT%\PhantomLink.exe" /Fo"%OUT%\\" ^
   fake_vpn.cpp "%OUT%\app.res" ^
   user32.lib gdi32.lib gdiplus.lib shell32.lib comdlg32.lib

if errorlevel 1 (
  echo [ERROR] compile failed
  exit /b 1
)

echo.
echo Build OK: %OUT%\PhantomLink.exe
