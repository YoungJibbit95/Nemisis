@echo off
setlocal EnableExtensions DisableDelayedExpansion
rem Cmd discards inherited PATH variables over 8191 characters.
set "launcherPy=%SystemRoot%\py.exe"
if exist "%launcherPy%" goto launch
set "launcherPy=%LocalAppData%\Programs\Python\Launcher\py.exe"
if exist "%launcherPy%" goto launch
"%SystemRoot%\System32\where.exe" py.exe >nul 2>nul
if errorlevel 1 goto python
set "launcherPy=py.exe"
:launch
"%launcherPy%" -3 -Es -B "%~dp0tools\launch_nemisis.py" %*
exit /b %errorlevel%
:python
python.exe -Es -B "%~dp0tools\launch_nemisis.py" %*
exit /b %errorlevel%
