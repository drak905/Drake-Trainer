@echo off
rem Crashlands trainer - double-click to remove it again.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0uninstall.ps1" %*
echo.
pause
