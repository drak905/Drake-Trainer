@echo off
title Dungeon Clawler Vietnamese v1 - Uninstall
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Uninstall.ps1" -GameDir "%~1"
echo.
pause
