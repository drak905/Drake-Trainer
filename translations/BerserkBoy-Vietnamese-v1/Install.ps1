# Berserk Boy - Vietnamese v1 installer. Run through Install.bat.
#   Install.bat                         -> add Vietnamese (it replaces the Simplified Chinese slot)
#   Install.bat -GameDir "E:\GOGGalaxy\BerserkBoy_Release"   (only if the folder is not found)
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
. (Join-Path $here "lib.ps1")

Write-Host "=== Berserk Boy - Vietnamese v1 - install ===" -ForegroundColor Cyan
$GameDir = Find-GameDir -GameDir $GameDir -Here $here -Quiet:$Quiet
if (-not $GameDir -or !(Test-Path -LiteralPath (Join-Path $GameDir $script:ExeName))) { throw "BERSERK BOY.exe not found. Re-run: Install.bat -GameDir ""<game folder>""" }
Write-Host "Game folder : $GameDir"
Test-GameClosed $GameDir
Assert-GameBuild $GameDir
Assert-DiskSpace $GameDir
$st = Get-AllStates $GameDir
foreach ($f in $script:Files) { Write-Host ("  {0,-20} {1}" -f $f.Name, $(if ($st[$f.Name] -eq "V") { "original" } else { "already Vietnamese" })) }
Move-All $GameDir "I" $here
Write-Host ""
Write-Host "Done. In the game: Options > LANGUAGE > the last entry, 'Tieng Viet' (it takes the place of Simplified Chinese). The choice is saved." -ForegroundColor Green
Write-Host "To remove: run Uninstall.bat (Simplified Chinese comes back). After a GOG update or Verify/Repair, run Install.bat again."
