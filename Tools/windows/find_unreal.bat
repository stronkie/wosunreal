@echo off
rem Stronkie Soft Unreal Kit - finds Unreal Engine 5.6 or 5.5 on this PC (sets UE=...)
set UE=
for %%V in (5.6 5.5) do (
  if not defined UE (
    for /f "tokens=2,*" %%a in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\%%V" /v InstalledDirectory 2^>nul ^| find "InstalledDirectory"') do set "UE=%%b"
    if not defined UE if exist "C:\Program Files\Epic Games\UE_%%V\Engine" set "UE=C:\Program Files\Epic Games\UE_%%V"
  )
)
if not defined UE (
  echo Unreal Engine 5.6 / 5.5 not found. Install it with the Epic Games Launcher.
  pause
  exit /b 1
)
echo Unreal Engine: %UE%
exit /b 0
