@echo off
rem 20XX trainer - double-click to uninstall. Leaves the game folder as it was before.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0uninstall.ps1" %*
echo.
pause
