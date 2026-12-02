# Death's Gambit: Afterlife - Trainer v4 uninstaller (v4.1).
#   trainer-only data.win       -> vanilla
#   Vietnamese + trainer        -> Vietnamese only (the translation is kept)
#   vanilla / Vietnamese only   -> nothing to do
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
. (Join-Path $here "lib.ps1")

$GameDir = Find-GameDir -GameDir $GameDir
$dataWin = Join-Path $GameDir "data.win"
if (!(Test-Path $dataWin)) { Write-Error "data.win not found in $GameDir." }
Test-GameClosed
$state = Get-State $dataWin
if ($state -eq "V" -or $state -eq "I") { Write-Host "No trainer in data.win ($($script:StateName[$state])). Nothing to do."; exit 0 }
if (-not $state) { Write-Error "data.win is not a known build. Nothing was changed. Use Epic 'Verify' to restore the original file." }
Assert-DiskSpace $GameDir
$target = if ($state -eq "B") { "I" } else { "V" }
$final = Move-State $GameDir $target $here
Write-Host "Trainer removed. data.win is now: $($script:StateName[$final])."
if ($final -eq "V" -and (Test-Path (Join-Path $GameDir "data.win.VANILLA"))) { Write-Host "You can delete data.win.VANILLA if you need the disk space." }
