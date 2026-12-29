@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0.." || exit /b 2
set "scene=reference"
set "mode=--aurelia-route"
if /i "%~1"=="-Original" set "scene=study"
if /i "%~1"=="-Cinematic" set "mode=--aurelia-route=cinematic"
if /i "%~1"=="-Competitive" set "mode=--aurelia-route=competitive"
if /i "%~1"=="-Ray" (
    set "NOVACORE_RAY_CONTACTS=1"
    set "mode=--aurelia-route=cinematic"
)
if /i "%~1"=="-Mask" (
    set "NOVACORE_RAY_CONTACTS=2"
    set "mode=--aurelia-route=cinematic"
)
if /i "%~1"=="-Cinematic" set "NOVACORE_RAY_CONTACTS=0"
if /i "%~1"=="-PlayCompetitive" set "mode=--competitive"
if /i "%~1"=="-Probe" set "mode=--check-map"
if /i "%~1"=="-Play" set "mode="
"build/playtest-vulkan/nemisis_game.exe" --map "configs/maps/aurelia-%scene%.world.json" %mode%
set "result=%errorlevel%"
popd
exit /b %result%
