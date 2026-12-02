# Death's Gambit: Afterlife - Trainer v4 installer (v4.1: knows the Vietnamese build, never replaces it).
#   vanilla data.win            -> trainer v4
#   Vietnamese-only data.win    -> Vietnamese + trainer v4
#   already trainer / both      -> nothing to do
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
. (Join-Path $here "lib.ps1")

$GameDir = Find-GameDir -GameDir $GameDir
$dataWin = Join-Path $GameDir "data.win"
if (!(Test-Path $dataWin)) { Write-Error "data.win not found in $GameDir. Run the game once, then retry." }
Test-GameClosed
Assert-DiskSpace $GameDir

$state = Get-State $dataWin
if ($state -eq "T" -or $state -eq "B") { Write-Host "Trainer v4 is already installed ($($script:StateName[$state])). Nothing to do."; exit 0 }
if (-not $state) { Write-Error "data.win is not a known build (game updated, or changed by another mod). Nothing was changed. Use Epic 'Verify', then run this again." }
$target = if ($state -eq "I") { "B" } else { "T" }
$final = Move-State $GameDir $target $here
Write-Host ""
Write-Host "Done. data.win is now: $($script:StateName[$final])."
Write-Host "F1 God+feathers | F2 Stamina/Soul/Ammo | F3 Essence bonus | F4 Unlimited jump | F5 One-hit kill (default OFF) | G +99999 essence"
Write-Host "To uninstall the trainer, run Revert-Patch.ps1 (a Vietnamese build stays Vietnamese)."
