@echo off
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Uninstall.ps1" %*
if errorlevel 1 echo. & echo Uninstall FAILED - see the message above. Nothing was changed unless it says so.
pause
