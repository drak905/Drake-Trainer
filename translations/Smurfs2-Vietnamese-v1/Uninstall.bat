@echo off
rem The Smurfs 2 - The Prisoner of the Green Stone - Vietnamese pack uninstaller
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Uninstall.ps1" %*
if errorlevel 1 (echo. & echo Uninstall failed. See the message above.)
pause
