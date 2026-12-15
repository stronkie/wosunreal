@echo off
rem Stronkie Soft Unreal Kit - builds the C++ code, then opens the game in Unreal.
rem If the build fails: send Claude the file build_log.txt (it is next to this file).
setlocal
cd /d "%~dp0"
call "%~dp0Tools\windows\find_unreal.bat" || exit /b 1
for %%P in ("%~dp0*.uproject") do set "PROJ=%%~fP" & set "NAME=%%~nP"
echo.
echo Building %NAME% (the first time takes 5-15 minutes) ...
call "%UE%\Engine\Build\BatchFiles\Build.bat" %NAME%Editor Win64 Development -Project="%PROJ%" -WaitMutex -NoHotReloadFromIDE > "%~dp0build_log.txt" 2>&1
if errorlevel 1 (
  echo.
  echo ===================== BUILD FAILED =====================
  findstr /i /c:"error" "%~dp0build_log.txt"
  echo ========================================================
  echo Send Claude the file build_log.txt  ^(or the lines above^).
  pause
  exit /b 1
)
echo Build OK - starting Unreal ...
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJ%"
