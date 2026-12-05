@echo off
setlocal
title Meganoid Vietnamese pack - uninstall
echo Meganoid Vietnamese pack v1 - uninstall
echo.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0uninstall.ps1" -GameDir "%~1"
echo.
pause
