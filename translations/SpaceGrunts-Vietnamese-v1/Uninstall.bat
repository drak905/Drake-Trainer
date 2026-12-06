@echo off
setlocal
title Space Grunts Vietnamese pack - uninstall
echo Space Grunts Vietnamese pack v1 - uninstall
echo (Tip: drag the game folder onto this file if it is not found automatically.)
echo.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0uninstall.ps1" -GameDir "%~1"
echo.
pause
