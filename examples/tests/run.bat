@echo off
rem Builds and runs the tests of the examples' arithmetic and text parts. MIT License.
rem They need no game. Run it from any command window, or double-click it: find-msvc.bat finds
rem the tools.
setlocal
set "WAIT_AT_END="
rem Explorer starts a double-clicked script with "cmd /c ...". !LINE! is read late, so that a folder
rem name with ( ) or & in it cannot break these lines. The copy is needed: replacing text in
rem cmdcmdline itself changes it for good.
setlocal EnableDelayedExpansion
set "LINE=!cmdcmdline!"
if /i not "!LINE:/c =!"=="!LINE!" (endlocal & set "WAIT_AT_END=1") else endlocal
cd /d "%~dp0"
call ..\common\find-msvc.bat || goto end
if not exist build mkdir build
cl /nologo /std:c++17 /O2 /EHsc /utf-8 /W4 /Fobuild\ /Febuild\tests.exe tests.cpp || (echo The build failed.& goto end)
build\tests.exe
:end
set "RESULT=%errorlevel%"
if defined WAIT_AT_END pause
exit /b %RESULT%
