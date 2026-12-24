@echo off
setlocal
cd /d "%~dp0.."
py -3 -B tools\studio_first_person.py
if errorlevel 1 goto failed
set "APP=%LOCALAPPDATA%\Programs\NovaCore Studio\current\Novacore-Engine\novacore_world_editor.exe"
if not exist "%APP%" set "APP=build\playtest-vulkan\Novacore-Engine\novacore_world_editor.exe"
"%APP%" --studio-ui --workspace animation --project-root . --map configs/maps/aurelia-study.world.json --asset-manifest build/studio-fpv46/assets.json --game build/playtest-vulkan/nemisis_game.exe --studio-layout build/studio-fpv46/FPS.ini
if not errorlevel 1 exit /b 0
:failed
echo Please build playtest-vulkan and update Studio.
pause
exit /b 1
