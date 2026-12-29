@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Nemisis - Aurelia Quality Preview
set "probe="
if /i "%~1"=="-Probe" set "probe=--vulkan-smoke"
pushd "%~dp0.." || exit /b 2
set "app=build/playtest-vulkan/nemisis_game.exe"
if not exist "%app%" goto missing
"%app%" --map configs/maps/aurelia-reference.world.json --quality-preview %probe%
set "result=%errorlevel%"
goto finish
:missing
echo Build the nemisis_latest_dev target with the playtest-vulkan CLion preset.
set "result=2"
:finish
popd
if "%result%"=="0" exit /b 0
echo Playtest exited with code %result%.
if not defined probe pause
exit /b %result%
