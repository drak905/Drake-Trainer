@echo off
rem Treasure of Nadia Trainer v1 - install. Drag the game folder onto this file if it is not found automatically.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" -GameDir "%~1"
echo.
pause
