@echo off
subst R: /D >nul 2>nul
subst R: "%~dp0.."
call "%~dp0Tools\find_ue.bat" || (pause & exit /b 1)
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "R:\RedStormUE\RedStorm.uproject"
