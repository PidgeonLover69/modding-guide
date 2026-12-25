@echo off
rem Builds and runs the tests of the examples' arithmetic and text parts. MIT License.
rem They need no game: run them in "x64 Native Tools Command Prompt for VS 2022", or in a
rem normal command window (find-msvc.bat finds the tools).
setlocal
cd /d "%~dp0"
call ..\common\find-msvc.bat || exit /b 1
if not exist build mkdir build
cl /nologo /std:c++17 /O2 /EHsc /utf-8 /W4 /Fobuild\ /Febuild\tests.exe tests.cpp || (echo The build failed.& exit /b 1)
build\tests.exe
