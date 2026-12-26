@echo off
setlocal
if exist "%~dp0..\build\playtest-vulkan\nemisis_match_server.exe" set "NEMISIS_MATCH_BIN=%~dp0..\build\playtest-vulkan"
"%~dp0..\LocalMatch.cmd" %*
