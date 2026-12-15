@echo off
rem Stronkie Soft Unreal Kit - finds Unreal Engine 5.9 ... 5.5 on this PC (sets UE=...)
set "UE="
for %%V in (5.9 5.8 5.7 5.6 5.5) do call :try %%V
if defined UE goto found
echo Unreal Engine not found. Expected for example C:\Users\%USERNAME%\Epic Games\UE_5.9
pause
exit /b 1
:found
echo Unreal Engine: %UE%
exit /b 0

:try
if defined UE exit /b 0
if exist "%USERPROFILE%\Epic Games\UE_%1\Engine\Binaries\Win64\UnrealEditor.exe" set "UE=%USERPROFILE%\Epic Games\UE_%1"
if defined UE exit /b 0
if exist "C:\Program Files\Epic Games\UE_%1\Engine\Binaries\Win64\UnrealEditor.exe" set "UE=C:\Program Files\Epic Games\UE_%1"
if defined UE exit /b 0
if exist "D:\Epic Games\UE_%1\Engine\Binaries\Win64\UnrealEditor.exe" set "UE=D:\Epic Games\UE_%1"
if defined UE exit /b 0
for /f "tokens=2,*" %%a in ('reg query "HKLM\SOFTWARE\EpicGames\Unreal Engine\%1" /v InstalledDirectory 2^>nul ^| find "InstalledDirectory"') do set "UE=%%b"
exit /b 0
