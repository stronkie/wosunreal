@echo off
rem Stronkie Soft Unreal Kit - builds the C++ code, then opens the game in Unreal.
rem Only if Content\Maps\Title / Village / Intro are missing, it makes them once first.
rem If the build fails: send Claude the file build_log.txt (next to this file).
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
echo Project: %PROJ%
echo.
echo Building %NAME% - the first time takes 5 to 15 minutes ...
call "%UE%\Engine\Build\BatchFiles\Build.bat" %NAME%Editor Win64 Development -Project="%PROJ%" -WaitMutex -NoHotReloadFromIDE > "%~dp0build_log.txt" 2>&1
if errorlevel 1 goto failed
echo Build OK

rem Maps missing (fresh kit / new game)? Make them once, in the background, then open normally.
set "NEEDMAPS="
if not exist "%~dp0Content\Maps\Title.umap" set "NEEDMAPS=1"
if not exist "%~dp0Content\Maps\Village.umap" set "NEEDMAPS=1"
if not exist "%~dp0Content\Maps\Intro.umap" set "NEEDMAPS=1"
if not defined NEEDMAPS goto assets
echo Making the maps Title, Village and Intro - one time only, please wait ...
"%UE%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJ%" -ExecutePythonScript="%~dp0Tools\unreal\make_maps.py" -unattended -nosplash -nop4 > "%~dp0make_maps_log.txt" 2>&1
if not exist "%~dp0Content\Maps\Title.umap" echo Maps could not be made - send Claude the file make_maps_log.txt

:assets
rem The kit's own small assets (glow + ground materials) and the packs' instancing - one time only.
if exist "%~dp0Saved\StronkieKit\assets_v2.done" goto launch
echo Making the kit's materials (glow, ground textures) and preparing the asset packs - one time only, a few minutes ...
"%UE%\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" "%PROJ%" -ExecutePythonScript="%~dp0Tools\unreal\make_assets.py" -unattended -nosplash -nop4 > "%~dp0make_assets_log.txt" 2>&1
if not exist "%~dp0Saved\StronkieKit\assets_v2.done" echo Kit materials could not be made - send Claude the file make_assets_log.txt (the game still works)

:launch
echo Starting Unreal ...
start "" "%UE%\Engine\Binaries\Win64\UnrealEditor.exe" "%PROJ%"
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
