@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0.." || exit /b 2
set "mode=--practice-6v6"
if /i "%~1"=="-Probe" set "mode=--practice-6v6-check"
if not exist "build\playtest-vulkan\nemisis_desktop.exe" (
    echo Build nemisis_desktop using the CLion playtest-vulkan preset.
    popd
    exit /b 2
)
"build\playtest-vulkan\nemisis_desktop.exe" %mode%
set "result=%errorlevel%"
popd
exit /b %result%
