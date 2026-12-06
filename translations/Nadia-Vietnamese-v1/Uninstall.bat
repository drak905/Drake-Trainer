@echo off
setlocal
title Treasure of Nadia Vietnamese pack - uninstall
echo Treasure of Nadia Vietnamese pack v1 - uninstall
echo (Tip: drag the game folder onto this file if it is not found automatically.)
echo.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0uninstall.ps1" -GameDir "%~1"
echo.
pause
