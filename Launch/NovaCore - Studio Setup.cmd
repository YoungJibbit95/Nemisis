@echo off
setlocal EnableExtensions DisableDelayedExpansion
set "interactive="
pushd "%~dp0.." || exit /b 2
if "%~1"=="" goto menu
for %%A in (inspect install validate update rollback uninstall) do if /i "%~1"=="%%A" (
    set "action=%%A"
    goto run
)
echo Usage: inspect ^| install ^| validate ^| update ^| rollback ^| uninstall
popd
exit /b 2
:menu
set "interactive=yes"
echo NovaCore Studio - current Windows user
echo Close installed Studio and game before changing versions.
echo 1 Inspect build   2 Install   3 Validate   4 Update   5 Rollback   6 Uninstall   Q Quit
"%SystemRoot%\System32\choice.exe" /c 123456Q /n
if errorlevel 7 goto quit
if errorlevel 6 (set "action=uninstall") else if errorlevel 5 (set "action=rollback") else if errorlevel 4 (set "action=update") else if errorlevel 3 (set "action=validate") else if errorlevel 2 (set "action=install") else if errorlevel 1 (set "action=inspect") else goto quit
:run
if exist "%SystemRoot%\py.exe" (
    "%SystemRoot%\py.exe" -3 -I -B tools\studio\studio_setup.py %action%
) else (
    py.exe -3 -I -B tools\studio\studio_setup.py %action%
)
set "result=%errorlevel%"
if defined interactive pause
popd
exit /b %result%
:quit
popd
exit /b 0
