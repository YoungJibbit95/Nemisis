@echo off
setlocal
if exist "%~dp0..\build\playtest-vulkan\nemisis_game.exe" set "NEMISIS_MATCH_BIN=%~dp0..\build\playtest-vulkan"
call "%~dp0..\Nemisis Launcher.cmd" %*
