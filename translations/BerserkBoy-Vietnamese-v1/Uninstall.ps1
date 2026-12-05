# Berserk Boy - Vietnamese v1 uninstaller. Run through Uninstall.bat. Simplified Chinese comes back.
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
. (Join-Path $here "lib.ps1")

Write-Host "=== Berserk Boy - Vietnamese v1 - uninstall ===" -ForegroundColor Cyan
$GameDir = Find-GameDir -GameDir $GameDir -Here $here -Quiet:$Quiet
if (-not $GameDir -or !(Test-Path -LiteralPath (Join-Path $GameDir $script:ExeName))) { throw "BERSERK BOY.exe not found. Re-run: Uninstall.bat -GameDir ""<game folder>""" }
Write-Host "Game folder : $GameDir"
Test-GameClosed $GameDir
Assert-GameBuild $GameDir
Assert-DiskSpace $GameDir
$st = Get-AllStates $GameDir
foreach ($f in $script:Files) { Write-Host ("  {0,-20} {1}" -f $f.Name, $(if ($st[$f.Name] -eq "V") { "original" } else { "Vietnamese" })) }
Move-All $GameDir "V" $here
Write-Host ""
Write-Host "Done. The original files are back (Simplified Chinese works again)." -ForegroundColor Green
$bk = Join-Path $GameDir $script:BackupDirName
if (Test-Path -LiteralPath $bk) { Write-Host "You can delete the folder '$($script:BackupDirName)' now (small backup of the original text files)." }
