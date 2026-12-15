@echo off
rem Stronkie Soft Unreal Kit - makes the standalone Windows game (Shipping), no editor needed:
rem   Build\Windows\<Project>.exe   (start it to test: Intro movie > Title > Village)
rem   <Title>_PC_V<version>_Unreal_Windows.zip   next to this file
rem If it fails: send Claude the file build_game_log.txt
setlocal
cd /d "%~dp0"
call "%~dp0Tools\windows\find_unreal.bat"
if errorlevel 1 exit /b 1
rem The player character (Manny + animations) comes from your Unreal install; copy it once.
if exist "%~dp0Content\Characters\Mannequins\Meshes\SKM_Manny_Simple.uasset" goto havemanny
echo Copying the Manny player character from Unreal ...
xcopy /E /I /Y /Q "%UE%\Templates\TemplateResources\High\Characters\Content" "%~dp0Content\Characters" >nul
if not exist "%~dp0Content\Characters\Mannequins\Meshes\SKM_Manny_Simple.uasset" echo WARNING: Manny not found in %UE%\Templates - the player will be invisible
:havemanny
set "PROJ="
for %%P in ("%~dp0*.uproject") do set "PROJ=%%~fP"
for %%P in ("%~dp0*.uproject") do set "NAME=%%~nP"
if not defined PROJ goto noproj
for /f "tokens=2 delims==" %%v in ('findstr /b "ProjectVersion=" Config\DefaultGame.ini') do set "VER=%%v"
for /f "tokens=2 delims==" %%t in ('findstr /b "GameTitle=" Config\DefaultGame.ini') do set "TITLE=%%t"
set "ZIPNAME=%TITLE: =%_PC_V%VER%_Unreal_Windows.zip"
set "ZIPNAME=%ZIPNAME:'=%"
echo Making %TITLE% V%VER% for Windows - cooking and packing takes 10 to 30 minutes ...
call "%UE%\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="%PROJ%" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -archive -archivedirectory="%~dp0Build" -prereqs -nodebuginfo -utf8output > "%~dp0build_game_log.txt" 2>&1
if errorlevel 1 goto failed
if not exist "%~dp0Build\Windows\%NAME%.exe" goto failed
copy /y "%~dp0Docs\ReadMe.txt" "%~dp0Build\Windows\ReadMe.txt" >nul 2>&1
if exist "%~dp0%ZIPNAME%" del "%~dp0%ZIPNAME%"
powershell -NoProfile -Command "Compress-Archive -Path '%~dp0Build\Windows\*' -DestinationPath '%~dp0%ZIPNAME%'"
echo.
echo DONE
echo   Game:  %~dp0Build\Windows\%NAME%.exe
echo   Zip:   %ZIPNAME%
echo Starting the game ...
start "" "%~dp0Build\Windows\%NAME%.exe"
pause
exit /b 0

:failed
echo.
echo ===================== BUILD FAILED =====================
findstr /i /c:"error" "%~dp0build_game_log.txt"
echo ========================================================
echo Send Claude the file build_game_log.txt
pause
exit /b 1

:noproj
echo No .uproject file found next to this file.
pause
exit /b 1
