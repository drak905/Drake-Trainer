@echo off
rem Next Up Hero - removes the Vietnamese language and sets a saved Vietnamese language back to English.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0uninstall.ps1" %*
echo.
pause
