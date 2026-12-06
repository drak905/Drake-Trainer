@echo off
rem Duck Paradox Vietnamese Language Pack v1 - installer. Optional: drag the game folder onto this file.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0Install.ps1" -GameDir "%~1"
if errorlevel 1 (
  echo.
  echo Install failed - see the message above.
)
echo.
pause
