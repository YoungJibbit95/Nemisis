@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "probe="
if /i "%~1"=="-Probe" set "probe=--studio-probe --studio-smoke"
pushd "%~dp0.." || exit /b 2
set "app=build/playtest-vulkan/Novacore-Engine/novacore_world_editor.exe"
if not exist "%app%" goto missing
if not exist "build/playtest-vulkan/nemisis_game.exe" goto missing
set "studioPy=%SystemRoot%\py.exe"
if not exist "%studioPy%" set "studioPy=py.exe"
"%studioPy%" -3 -I -B tools\studio_first_person.py
if errorlevel 1 (
    echo Cannot prepare the first-person catalog. Check Python 3 and the cooked rig.
    set "result=3"
    goto finish
)
"%app%" --studio-ui --workspace animation --project-root . --map configs/maps/aurelia-reference.world.json --asset-manifest build/studio-fpv46/assets.json --game build/playtest-vulkan/nemisis_game.exe --studio-layout build/studio-fpv46/FPS.ini %probe%
set "result=%errorlevel%"
goto finish
:missing
echo Build nemisis_first_person_dev with the playtest-vulkan CLion preset.
set "result=2"
:finish
popd
if "%result%"=="0" exit /b 0
if not defined probe pause
exit /b %result%
