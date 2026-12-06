@echo off
setlocal
title Treasure of Nadia Vietnamese pack - install
echo Treasure of Nadia Vietnamese pack v1 - install
echo (Tip: drag the game folder onto this file if it is not found automatically.)
echo.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0install.ps1" -GameDir "%~1"
echo.
pause
