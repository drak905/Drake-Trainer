# Mark of the Deep - Vietnamese language pack - uninstaller. Run via Uninstall.bat.
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$PakName = "pakchunk99-Windows_P.pak"
$ManifestName = "MOTD_Vietnamese_install.json"
$ExeRel = "MarkOfTheDeep\Binaries\Win64\MarkOfTheDeep-Win64-Shipping.exe"
function Test-GameRoot([string]$p) { return ($p -and (Test-Path (Join-Path $p $ExeRel))) }

function Find-GameDir {
    $cands = @()
    $dirs = @()
    try { $dirs += (Join-Path (Get-ItemProperty "HKLM:\SOFTWARE\WOW6432Node\Epic Games\EpicGamesLauncher" -ErrorAction Stop).AppDataPath "Manifests") } catch {}
    $dirs += (Join-Path $env:ProgramData "Epic\EpicGamesLauncher\Data\Manifests")
    foreach ($d in $dirs) {
        if (Test-Path $d) {
            foreach ($f in Get-ChildItem $d -Filter *.item -ErrorAction SilentlyContinue) {
                try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json; if ($j.InstallLocation) { $cands += $j.InstallLocation } } catch {}
            }
        }
    }
    $dat = Join-Path $env:ProgramData "Epic\UnrealEngineLauncher\LauncherInstalled.dat"
    if (Test-Path $dat) {
        try { foreach ($i in (Get-Content $dat -Raw | ConvertFrom-Json).InstallationList) { if ($i.InstallLocation) { $cands += $i.InstallLocation } } } catch {}
    }
    foreach ($c in ($cands | Select-Object -Unique)) { if (Test-GameRoot $c) { return $c } }
    $names = @("EpicGames", "Epic Games", "Program Files\Epic Games", "Program Files (x86)\Epic Games", "Games", "Games\Epic Games", "Games\EpicGames")
    foreach ($drv in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
        foreach ($n in $names) {
            $base = Join-Path $drv.Root $n
            if (Test-Path $base) { foreach ($sub in Get-ChildItem $base -Directory -ErrorAction SilentlyContinue) { if (Test-GameRoot $sub.FullName) { return $sub.FullName } } }
        }
    }
    return $null
}

Write-Host "=== Mark of the Deep - Vietnamese pack - uninstall ===" -ForegroundColor Cyan
if (-not $GameDir) { $GameDir = Find-GameDir }
if (-not $GameDir -and -not $Quiet) { $GameDir = Read-Host "Enter the game folder (the one that contains MarkOfTheDeep.exe)" }
if (-not $GameDir) { throw "Game folder not found." }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameRoot $GameDir) -and (Test-GameRoot (Split-Path -Parent $GameDir))) { $GameDir = Split-Path -Parent $GameDir }
if (-not (Test-GameRoot $GameDir)) { throw "Not a Mark of the Deep install: $GameDir" }
if (@(Get-Process -Name "MarkOfTheDeep-Win64-Shipping", "MarkOfTheDeep" -ErrorAction SilentlyContinue | Where-Object { -not $_.Path -or $_.Path -like "$GameDir*" }).Count -gt 0) { throw "Close the game first." }

$paks = Join-Path $GameDir "MarkOfTheDeep\Content\Paks"
$dst = Join-Path $paks $PakName
$manifestPath = Join-Path $paks $ManifestName
$man = $null; if (Test-Path $manifestPath) { try { $man = Get-Content $manifestPath -Raw | ConvertFrom-Json } catch {} }
if (Test-Path $dst) {
    $cur = (Get-FileHash $dst -Algorithm SHA256).Hash
    if ($man -and $man.pak_sha256 -eq $cur) {
        Remove-Item $dst -Force; Write-Host "removed $PakName"
    } elseif ($man) {
        Write-Host "$PakName was changed after install (not our file). Left in place." -ForegroundColor Yellow
    } else {
        Write-Host "No install record found; $PakName left in place (it may not be ours)." -ForegroundColor Yellow
    }
}
if ($man -and $man.other_pak_backup) {
    $b = Join-Path $paks $man.other_pak_backup
    if ((Test-Path $b) -and -not (Test-Path $dst)) { Move-Item $b $dst; Write-Host "restored the pakchunk99 file that was there before" }
}
if (Test-Path $manifestPath) { Remove-Item $manifestPath -Force }
Write-Host "Vietnamese pack uninstalled. The game's own files and your saves were never modified." -ForegroundColor Green
