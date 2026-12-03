@echo off
rem Enter the Gungeon Offline Trainer - uninstaller. Optional: drag the game folder onto this file.
powershell -NoProfile -ExecutionPolicy Bypass -File "%~dp0uninstall.ps1" -GameDir "%~1"
if errorlevel 1 (
  echo.
  echo Uninstall failed - see the message above.
)
echo.
pause
