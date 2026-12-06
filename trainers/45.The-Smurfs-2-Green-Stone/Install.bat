@echo off
rem The Smurfs 2 - The Prisoner of the Green Stone Trainer v1.0.0 - installer
rem Optional: Install.bat -GameDir "E:\GOGGalaxy\The Smurfs 2 - The Prisoner of the Green Stone"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install.ps1" %*
if errorlevel 1 (echo. & echo Install failed. See the message above.)
pause
