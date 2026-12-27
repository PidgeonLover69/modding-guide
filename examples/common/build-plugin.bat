@echo off
rem build-plugin.bat: the steps that build one example. Each example's build.bat calls it with
rem its own folder, the plugin's name and its .cpp file. Part of the modding guide examples, MIT License.
rem
rem   build-plugin.bat FOLDER NAME SOURCE [MODS_FOLDER]
rem
rem It makes FOLDER\build\NAME.asi. With MODS_FOLDER it also copies the plugin there.
rem Started by a double click, or by dropping the mods folder on build.bat, it waits for a key at
rem the end, so that you can read what it says.
setlocal
set "NAME=%~2"
set "SOURCE=%~3"
set "MODS=%~4"
set "WAIT_AT_END="
rem Explorer starts a double-clicked script with "cmd /c ...". !LINE! is read late, so that a folder
rem name with ( ) or & in it cannot break these lines. The copy is needed: replacing text in
rem cmdcmdline itself changes it for good.
setlocal EnableDelayedExpansion
set "LINE=!cmdcmdline!"
if /i not "!LINE:/c =!"=="!LINE!" (endlocal & set "WAIT_AT_END=1") else endlocal
cd /d "%~1" || goto failed
call "%~dp0find-msvc.bat" || goto failed
if not exist build mkdir build

rem 1. An import library for ViceHook.dll, made from the list of its functions.
lib /nologo /machine:x64 /def:"%~dp0loader.def" /out:build\ViceHook.lib || goto failed

rem 2. Compile and link the plugin. /LD makes a DLL; the file name ends in .asi.
cl /nologo /std:c++17 /O2 /EHsc /MT /utf-8 /W4 /I"%~dp0." /Fobuild\ /LD "%SOURCE%" ^
   /link build\ViceHook.lib /OUT:build\%NAME%.asi /IMPLIB:build\%NAME%.lib || goto failed
echo.
echo Built %CD%\build\%NAME%.asi

rem 3. Optional: copy it into the mods folder named on the command line.
if "%MODS%"=="" goto done
if not exist "%MODS%\ViceHook.dll" (echo There is no ViceHook.dll in "%MODS%". Is that the mods folder?& goto failed)
copy /y build\%NAME%.asi "%MODS%\" >nul || (echo Could not copy it there. Close the game and try again.& goto failed)
echo Copied to %MODS%. In the game, press Insert to load the plugins again.

:done
if defined WAIT_AT_END pause
exit /b 0

:failed
echo.
echo The build failed. The first error above says why. See docs\02-setting-up.md, "When it does not work".
if defined WAIT_AT_END pause
exit /b 1
