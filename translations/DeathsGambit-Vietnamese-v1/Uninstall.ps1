# Death's Gambit: Afterlife - Vietnamese v1 uninstaller. Run through Uninstall.bat.
#   Uninstall.bat            -> remove Vietnamese, keep trainer v4 if it is installed
#   Uninstall.bat -Vanilla   -> remove Vietnamese AND the trainer (back to the original data.win)
param([string]$GameDir = "", [switch]$Vanilla, [switch]$Quiet)
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
. (Join-Path $here "lib.ps1")

Write-Host "=== Death's Gambit: Afterlife - Vietnamese v1 - uninstall ===" -ForegroundColor Cyan
$GameDir = Find-GameDir -GameDir $GameDir -Quiet:$Quiet
if (-not $GameDir -or !(Test-Path (Join-Path $GameDir "data.win"))) { throw "data.win not found. Re-run: Uninstall.bat -GameDir ""<game folder>""" }
Write-Host "Game folder : $GameDir"
Test-GameClosed
Assert-DiskSpace $GameDir
$dataWin = Join-Path $GameDir "data.win"
$state = Get-State $dataWin
if (-not $state) { throw "data.win is not one of the four known builds. Use Epic 'Verify' to restore the original. Nothing was changed." }
Write-Host "data.win now: $($script:StateName[$state])"
$target = if ($Vanilla) { "V" } elseif ($state -eq "B" -or $state -eq "T") { "T" } else { "V" }

$final = Move-State $GameDir $target $here
$fontDst = Join-Path $GameDir "noto_vi.ttf"
if ((Test-Path $fontDst) -and ((Get-FileHash $fontDst -Algorithm SHA256).Hash -eq $script:FontSha)) { Remove-Item -LiteralPath $fontDst -Force; Write-Host "Removed noto_vi.ttf" }
Write-Host ""
Write-Host "Done. data.win is now: $($script:StateName[$final])." -ForegroundColor Green
if ($final -eq "V" -and (Test-Path (Join-Path $GameDir "data.win.VANILLA"))) { Write-Host "You can delete data.win.VANILLA (original copy, about 470 MB) if you need the space." }
