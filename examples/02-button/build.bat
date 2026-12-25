@echo off
rem Builds Button.asi from button.cpp. Part of the modding guide examples, MIT License.
rem
rem   build.bat                    builds build\Button.asi
rem   build.bat "C:\path\to\mods"  builds it and copies it into that mods folder
setlocal
cd /d "%~dp0"
call ..\common\find-msvc.bat || exit /b 1
if not exist build mkdir build

rem 1. An import library for ViceHook.dll, made from the list of its functions.
lib /nologo /machine:x64 /def:..\common\loader.def /out:build\ViceHook.lib || goto failed

rem 2. Compile and link the plugin. /LD makes a DLL; the file name ends in .asi.
cl /nologo /std:c++17 /O2 /EHsc /MT /utf-8 /W4 /I..\common /Fobuild\ /LD button.cpp ^
   /link build\ViceHook.lib /OUT:build\Button.asi /IMPLIB:build\Button.lib || goto failed
echo Built build\Button.asi

rem 3. Optional: copy it into the mods folder named on the command line.
if "%~1"=="" exit /b 0
if not exist "%~1\ViceHook.dll" echo There is no ViceHook.dll in "%~1". Is that the mods folder?& exit /b 1
copy /y build\Button.asi "%~1\" >nul || (echo Could not copy it there. Close the game and try again.& exit /b 1)
echo Copied to %~1. In the game, press Insert to load the plugins again.
exit /b 0

:failed
echo The build failed. The first error above says why. See docs\02-setting-up.md, "When it does not work".
exit /b 1
