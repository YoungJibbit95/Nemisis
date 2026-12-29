@echo off
setlocal EnableExtensions DisableDelayedExpansion
pushd "%~dp0.." || exit /b 2
set "mode="
if /i "%~1"=="-Play" set "mode=--play"
if /i "%~1"=="-Both" set "mode=--both"
if /i "%~1"=="-Probe" set "mode=--cpu"
if not "%~1"=="" if not defined mode (
    echo Usage: "%~nx0" [-Play ^| -Both ^| -Probe]
    popd
    exit /b 2
)
rem cmd.exe may drop PATH when the inherited variable exceeds 8191 characters.
set "launcher=%SystemRoot%\py.exe"
if not exist "%launcher%" set "launcher=py.exe"
if exist "%launcher%" goto runpy
"%SystemRoot%\System32\where.exe" py.exe >nul 2>nul
if not errorlevel 1 goto runpy
python.exe -B "tools\performance\aurelia_duel.py" %mode%
goto finish
:runpy
"%launcher%" -3 -B "tools\performance\aurelia_duel.py" %mode%
:finish
set "result=%errorlevel%"
popd
if not "%result%"=="0" if "%~1"=="" pause
exit /b %result%
