@echo off
rem Mark of the Deep Trainer - installer. Optional: Install.bat -GameDir "D:\Epic Games\MarkoftheDeep"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install.ps1" %*
if errorlevel 1 (echo. & echo Install failed. See the message above.)
pause
