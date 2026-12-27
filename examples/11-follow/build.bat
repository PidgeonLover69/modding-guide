@echo off
rem Builds Follow.asi from follow.cpp. Part of the modding guide examples, MIT License.
rem
rem   build.bat                    builds build\Follow.asi
rem   build.bat "C:\path\to\mods"  builds it and copies it into that mods folder
rem
rem A double click works too. The steps are in ..\common\build-plugin.bat.
call "%~dp0..\common\build-plugin.bat" "%~dp0" Follow follow.cpp %*
