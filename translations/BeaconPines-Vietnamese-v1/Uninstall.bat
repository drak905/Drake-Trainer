@echo off
title Dungeon Clawler Trainer - Uninstall
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Uninstall.ps1" -GameDir "%~1"
echo.
pause
