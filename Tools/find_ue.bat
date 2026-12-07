@echo off
rem Find the installed Unreal Engine 5 (newest UE_5.x under Epic Games). Set RS_UE to override.
if defined RS_UE (
  set "UE=%RS_UE%"
  goto :check
)
set "UE="
for /d %%D in ("C:\Program Files\Epic Games\UE_5.*") do (
  if exist "%%~fD\Engine\Binaries\Win64\UnrealEditor.exe" set "UE=%%~fD"
)
:check
if not exist "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" (
  echo Unreal Engine 5 not found under C:\Program Files\Epic Games
  exit /b 1
)
exit /b 0
