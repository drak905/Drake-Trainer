@echo off
rem Berserk Boy trainer - double-click to install. Finds the game on any drive.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" %*
echo.
pause
