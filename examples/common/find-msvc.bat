@echo off
rem find-msvc.bat: makes the Visual Studio C++ tools (cl, link, lib) usable in this window.
rem Each example's build.bat calls it. Part of the modding guide examples, MIT License.
rem
rem If cl already works (you opened "x64 Native Tools Command Prompt for VS 2022"), nothing
rem changes. Otherwise vswhere, which comes with every Visual Studio installer, tells where the
rem newest C++ tools are, and vcvars64.bat sets this window up for 64-bit builds.
where cl >nul 2>&1
if not errorlevel 1 exit /b 0
set "VSWHERE=%ProgramFiles(x86)%\Microsoft Visual Studio\Installer\vswhere.exe"
if not exist "%VSWHERE%" goto missing
set "VSDIR="
for /f "usebackq delims=" %%I in (`"%VSWHERE%" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath`) do set "VSDIR=%%I"
if not defined VSDIR goto missing
if not exist "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" goto missing
call "%VSDIR%\VC\Auxiliary\Build\vcvars64.bat" >nul
where cl >nul 2>&1
if not errorlevel 1 exit /b 0
:missing
echo The Visual Studio C++ tools were not found.
echo Install "Build Tools for Visual Studio 2022" with "Desktop development with C++".
echo See docs\02-setting-up.md.
exit /b 1
