@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Nemisis - World Studio
set "probe="
if /i "%~1"=="-Probe" set "probe=--studio-probe --studio-smoke"
pushd "%~dp0.." || exit /b 2
set "app=build/playtest-vulkan/Novacore-Engine/novacore_world_editor.exe"
if not exist "%app%" goto missing
if not exist "build/playtest-vulkan/nemisis_game.exe" goto missing
"%app%" --studio-ui --workspace world --project-root . --map configs/maps/aurelia-study.world.json --asset-manifest configs/assets/nemisis_assets.json --game build/playtest-vulkan/nemisis_game.exe --studio-layout build/playtest-vulkan/NovaCore_Aurelia_World_Studio.ini %probe%
set "result=%errorlevel%"
goto finish
:missing
echo Build the nemisis_studio_dev target with the playtest-vulkan CLion preset.
set "result=2"
:finish
popd
if "%result%"=="0" exit /b 0
echo World Studio exited with code %result%.
if not defined probe pause
exit /b %result%
