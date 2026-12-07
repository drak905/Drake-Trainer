@echo off
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0Patch-SnakeCore.ps1" -Action Install %*
if errorlevel 1 (
  pause
  exit /b 1
)
pause
