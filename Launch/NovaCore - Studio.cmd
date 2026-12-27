@echo off
setlocal EnableExtensions DisableDelayedExpansion
title NovaCore Studio
set "probe="
if /i "%~1"=="-Probe" set "probe=--studio-probe --studio-smoke"
pushd "%~dp0.." || exit /b 2
set "app=build/playtest-vulkan/Novacore-Engine/novacore_world_editor.exe"
if /i "%~1"=="-Installed" goto installed
if not exist "%app%" goto missing
if not exist "build/playtest-vulkan/nemisis_game.exe" goto missing
rem Keep probe arguments untouched. Interactive launches use the optional tail for the FP catalog.
if defined probe goto launch
if not exist "build\playtest-vulkan\project-fps-candidate\arms_ready.glb" goto launch
if not exist "build\playtest-vulkan\project-fps-candidate\rifle_ready.glb" goto launch
set "studioPy=%SystemRoot%\py.exe"
if not exist "%studioPy%" set "studioPy=py.exe"
rem Older Studio versions reject unknown options.
"%app%" --help | "%SystemRoot%\System32\findstr.exe" /L /C:"--first-person-manifest" >nul
if errorlevel 1 goto launch
"%studioPy%" -3 -I -B tools\studio_first_person.py && set "probe=--first-person-manifest build/studio-fpv46/assets.json"
:launch
"%app%" --studio-ui --workspace world --project-root . --map configs/maps/nysa-sample-bay.world.json --asset-manifest configs/assets/nemisis_assets.json --game build/playtest-vulkan/nemisis_game.exe --studio-layout build/playtest-vulkan/NovaCore_World_Editor.ini %probe%
set "result=%errorlevel%"
goto finish
:installed
set "studioRoot=%LOCALAPPDATA%\Programs\NovaCore Studio\current"
set "layout=%LOCALAPPDATA%\NovaCore Studio\Layouts\NovaCore Studio.ini"
if defined NOVACORE_STUDIO_LOCATION set "studioRoot=%NOVACORE_STUDIO_LOCATION%\NovaCore Studio\current"
if defined NOVACORE_STUDIO_LOCATION set "layout=%NOVACORE_STUDIO_LOCATION%\Settings\NovaCore Studio\Layouts\NovaCore Studio.ini"
set "app=%studioRoot%\Novacore-Engine\novacore_world_editor.exe"
if not exist "%app%" goto missingInstalled
if not exist "%studioRoot%\nemisis_game.exe" goto missingInstalled
if /i "%~2"=="-Probe" set "probe=--studio-probe --studio-smoke"
"%app%" --studio-ui --workspace world --project-root . --map configs/maps/nysa-sample-bay.world.json --asset-manifest configs/assets/nemisis_assets.json --game "%studioRoot%\nemisis_game.exe" --studio-layout "%layout%" %probe%
set "result=%errorlevel%"
goto finish
:missingInstalled
echo Studio installation is incomplete. Check NovaCore - Studio Setup.
set "result=2"
goto finish
:missing
echo Build the nemisis_studio_dev target with the playtest-vulkan CLion preset.
set "result=2"
:finish
popd
if "%result%"=="0" exit /b 0
echo World Studio exited with code %result%.
if /i not "%~1"=="-Probe" if /i not "%~2"=="-Probe" pause
exit /b %result%
