@echo off
setlocal EnableExtensions DisableDelayedExpansion
title Nemisis - Main Menu
set "probe="
if /i "%~1"=="-Probe" set "probe=--menu-flow-smoke-test"
pushd "%~dp0.." || exit /b 2
set "app=build/playtest-vulkan/nemisis_game.exe"
if not exist "%app%" goto missing
"%app%" --game %probe%
set "result=%errorlevel%"
goto finish
:missing
echo Build the nemisis_latest_dev target with the playtest-vulkan CLion preset.
set "result=2"
:finish
popd
if "%result%"=="0" exit /b 0
echo Main Menu exited with code %result%.
if not defined probe pause
exit /b %result%
