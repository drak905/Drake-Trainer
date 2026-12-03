@echo off
rem Wonder Boy: The Dragon's Trap trainer - double-click to remove it and restore the game folder.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0uninstall.ps1" %*
echo.
pause
