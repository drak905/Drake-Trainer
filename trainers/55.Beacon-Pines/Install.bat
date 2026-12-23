@echo off
title Dungeon Clawler Trainer - Install
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install.ps1" -GameDir "%~1"
echo.
pause
