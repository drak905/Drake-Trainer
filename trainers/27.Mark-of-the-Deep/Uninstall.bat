@echo off
rem Mark of the Deep Trainer - uninstaller. Optional: Uninstall.bat -GameDir "D:\Epic Games\MarkoftheDeep"
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Uninstall.ps1" %*
if errorlevel 1 (echo. & echo Uninstall failed. See the message above.)
pause
