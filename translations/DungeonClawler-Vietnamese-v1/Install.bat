@echo off
title Dungeon Clawler Vietnamese v1 - Install
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install.ps1" -GameDir "%~1"
echo.
pause
