@echo off
rem Spelunky HD trainer - double-click to install. Finds the GOG game folder (or drag the game folder onto this file).
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" %*
echo.
pause
