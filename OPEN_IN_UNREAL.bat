@echo off
rem Stronkie Soft Unreal Kit - builds the C++ code, then opens the game in Unreal.
rem The first time it also makes the maps (Title, Village, Intro) in Content\Maps.
rem If the build fails: send Claude the file build_log.txt (next to this file).
setlocal
cd /d "%~dp0"
call "%~dp0Tools\windows\find_unreal.bat"
if errorlevel 1 exit /b 1
set "PROJ="
for %%P in ("%~dp0*.uproject") do set "PROJ=%%~fP"
for %%P in ("%~dp0*.uproject") do set "NAME=%%~nP"
if not defined PROJ goto noproj
echo Project: %PROJ%
echo.
echo Building %NAME% - the first time takes 5 to 15 minutes ...
call "%UE%\Engine\Build\BatchFiles\Build.bat" %NAME%Editor Win64 Development -Project="%PROJ%" -WaitMutex -NoHotReloadFromIDE > "%~dp0build_log.txt" 2>&1
if errorlevel 1 goto failed
echo Build OK - starting Unreal ...
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJ%" -ExecutePythonScript="%~dp0Tools\unreal\make_maps.py"
exit /b 0

:failed
echo.
echo ===================== BUILD FAILED =====================
findstr /i /c:"error" "%~dp0build_log.txt"
echo ========================================================
echo Send Claude the file build_log.txt
pause
exit /b 1

:noproj
echo No .uproject file found next to this file.
pause
exit /b 1
