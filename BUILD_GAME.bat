@echo off
rem Stronkie Soft Unreal Kit - makes the Windows game (Shipping) and zips it:
rem   <Game>_PC_V<version>_Unreal_Windows.zip   next to this file.
rem If it fails: send Claude the file build_game_log.txt
setlocal
cd /d "%~dp0"
call "%~dp0Tools\windows\find_unreal.bat" || exit /b 1
for %%P in ("%~dp0*.uproject") do set "PROJ=%%~fP" & set "NAME=%%~nP"
for /f "tokens=2 delims==" %%v in ('findstr /b "ProjectVersion=" Config\DefaultGame.ini') do set "VER=%%v"
for /f "tokens=2 delims==" %%t in ('findstr /b "GameTitle=" Config\DefaultGame.ini') do set "TITLE=%%t"
set "ZIPNAME=%TITLE: =%_PC_V%VER%_Unreal_Windows.zip"
set "ZIPNAME=%ZIPNAME:'=%"
echo Making %TITLE% V%VER% for Windows (this takes a while: cooking + packing) ...
if exist "%~dp0Packaged" rmdir /s /q "%~dp0Packaged"
call "%UE%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%PROJ%" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -archive -archivedirectory="%~dp0Packaged" -prereqs -nodebuginfo -utf8output > "%~dp0build_game_log.txt" 2>&1
if errorlevel 1 (
  echo.
  echo ===================== BUILD FAILED =====================
  findstr /i /c:"error" "%~dp0build_game_log.txt"
  echo ========================================================
  echo Send Claude the file build_game_log.txt
  pause
  exit /b 1
)
copy /y "%~dp0Docs\ReadMe.txt" "%~dp0Packaged\Windows\ReadMe.txt" >nul 2>&1
if exist "%~dp0%ZIPNAME%" del "%~dp0%ZIPNAME%"
powershell -NoProfile -Command "Compress-Archive -Path '%~dp0Packaged\Windows\*' -DestinationPath '%~dp0%ZIPNAME%'"
echo.
echo DONE: %ZIPNAME%
pause
