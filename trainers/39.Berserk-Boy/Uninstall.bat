@echo off
rem Berserk Boy trainer - double-click to remove the trainer again.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0uninstall.ps1" %*
echo.
pause
