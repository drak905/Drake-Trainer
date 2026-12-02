# Death's Gambit: Afterlife - Vietnamese v1 installer. Run through Install.bat.
#   Install.bat                 -> add Vietnamese (keeps trainer v4 if it is already installed)
#   Install.bat -WithTrainer    -> add Vietnamese AND trainer v4
#   Install.bat -GameDir "F:\EpicGames\DeathsGambitAfterlifMUr7y"   (only if the folder is not found)
param([string]$GameDir = "", [switch]$WithTrainer, [switch]$Quiet)
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
. (Join-Path $here "lib.ps1")

Write-Host "=== Death's Gambit: Afterlife - Vietnamese v1 - install ===" -ForegroundColor Cyan
$GameDir = Find-GameDir -GameDir $GameDir -Quiet:$Quiet
if (-not $GameDir -or !(Test-Path (Join-Path $GameDir "data.win"))) { throw "data.win not found. Re-run: Install.bat -GameDir ""<game folder>""" }
Write-Host "Game folder : $GameDir"
Test-GameClosed
Assert-DiskSpace $GameDir
$dataWin = Join-Path $GameDir "data.win"
$state = Get-State $dataWin
if (-not $state) { throw "data.win is not one of the four known builds (game updated, or changed by another mod). Use Epic 'Verify' to restore the original, then run this again. Nothing was changed." }
Write-Host "data.win now: $($script:StateName[$state])"
$hasTrainer = ($state -eq "T" -or $state -eq "B")
$target = if ($WithTrainer -or $hasTrainer) { "B" } else { "I" }

# font first (a missing font only breaks Vietnamese letters, never the game)
$fontSrc = Join-Path $here "noto_vi.ttf"
$fontDst = Join-Path $GameDir "noto_vi.ttf"
if (!(Test-Path $fontSrc)) { throw "noto_vi.ttf is missing from the package." }
if ((Get-FileHash $fontSrc -Algorithm SHA256).Hash -ne $script:FontSha) { throw "noto_vi.ttf in the package is damaged." }

$final = Move-State $GameDir $target $here
Copy-Item -LiteralPath $fontSrc -Destination $fontDst -Force
Write-Host ""
Write-Host "Done. data.win is now: $($script:StateName[$final])." -ForegroundColor Green
Write-Host "In the game: Options > Language > Tieng Viet (last entry). The choice is saved. Voice lines stay English."
if ($final -eq "B") { Write-Host "Trainer: F1 God | F2 Stamina/Soul/Ammo | F3 Essence bonus | F4 Unlimited jump | F5 One-hit kill (default OFF) | G +99999 essence" }
Write-Host "To remove: run Uninstall.bat. After a game update or Epic 'Verify', run Install.bat again."
