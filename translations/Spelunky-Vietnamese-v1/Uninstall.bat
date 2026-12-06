@echo off
setlocal
title Spelunky Vietnamese pack - uninstall
echo Spelunky HD (GOG) Vietnamese pack v1 - uninstall (Italian comes back)
echo (Tip: drag the game folder onto this file if it is not found automatically.)
echo.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0uninstall.ps1" -GameDir "%~1"
echo.
pause
