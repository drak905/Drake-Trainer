@echo off
rem The Smurfs 2 - The Prisoner of the Green Stone - Vietnamese pack installer
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install.ps1" %*
if errorlevel 1 (echo. & echo Install failed. See the message above.)
pause
