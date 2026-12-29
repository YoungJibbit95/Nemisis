@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0.." || exit /b 2
set "mode=--benchmark"
set "NEMISIS_BENCHMARK_SERIES="
if /i "%~1"=="-Series" set "NEMISIS_BENCHMARK_SERIES=1"
if /i "%~1"=="-Probe" set "mode=--benchmark-check"
if not exist "build\playtest-vulkan\nemisis_desktop.exe" (
    echo Build nemisis_desktop using the CLion playtest-vulkan preset.
    popd
    exit /b 2
)
"build\playtest-vulkan\nemisis_desktop.exe" %mode%
set "result=%errorlevel%"
if /i not "%~1"=="-Probe" pause
popd
exit /b %result%
