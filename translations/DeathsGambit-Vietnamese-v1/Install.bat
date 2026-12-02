@echo off
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install.ps1" %*
if errorlevel 1 echo. & echo Install FAILED - see the message above. Nothing was changed unless it says so.
pause
