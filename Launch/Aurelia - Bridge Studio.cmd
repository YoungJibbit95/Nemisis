@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0.." || exit /b 2
set "app=build\playtest-vulkan\Novacore-Engine\novacore_world_editor.exe"
set "probe="
if /i "%~1"=="-Probe" set "probe=--studio-probe --studio-smoke"
if not exist "%app%" (
    echo Build nemisis_studio_dev with the playtest-vulkan preset.
    popd
    exit /b 2
)
"%app%" --studio-ui --workspace world --project-root . --map configs/maps/aurelia-reference.world.json --asset-manifest configs/assets/nemisis_assets.json --game build/playtest-vulkan/nemisis_game.exe --studio-view -97 1.90 -29 -157 -9 74 %probe%
set "result=%errorlevel%"
popd
if not "%result%"=="0" if "%~1"=="" pause
exit /b %result%
