# The Smurfs 2 - The Prisoner of the Green Stone - Vietnamese Pack Uninstaller. Run via Uninstall.bat.
param([Parameter(Position=0)][string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$PakName = "pakchunk99-WindowsNoEditor_P.pak"
$ManifestName = "Smurfs2_Vietnamese_install.json"
$ExeRel = "SM2\Binaries\Win64\SM2-Win64-Shipping.exe"

function Test-GameRoot([string]$p) { return ($p -and (Test-Path (Join-Path $p $ExeRel))) }

function Find-GameDir {
    $cands = @()
    foreach ($rk in @(
        "HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1906012961",
        "HKLM:\SOFTWARE\GOG.com\Games\1906012961"
    )) {
        try { $v = (Get-ItemProperty $rk -ErrorAction Stop).path; if ($v) { $cands += $v.TrimEnd('\') } } catch {}
    }
    foreach ($c in ($cands | Select-Object -Unique)) { if (Test-GameRoot $c) { return $c } }
    $names = @(
        "GOGGalaxy", "GOG Games", "Program Files\GOG Galaxy\Games", "Program Files (x86)\GOG Galaxy\Games",
        "SteamLibrary\steamapps\common", "Program Files (x86)\Steam\steamapps\common", "Program Files\Steam\steamapps\common",
        "EpicGames", "Epic Games", "Program Files\Epic Games", "Games", "Games\GOG", "Games\EpicGames"
    )
    foreach ($drv in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
        foreach ($n in $names) {
            $base = Join-Path $drv.Root $n
            if (Test-Path $base) { foreach ($sub in Get-ChildItem $base -Directory -ErrorAction SilentlyContinue) { if (Test-GameRoot $sub.FullName) { return $sub.FullName } } }
        }
    }
    return $null
}

Write-Host "=== The Smurfs 2: Green Stone - Vietnamese pack - uninstall ===" -ForegroundColor Cyan
if (-not $GameDir) { $GameDir = Find-GameDir }
if (-not $GameDir -and -not $Quiet) { $GameDir = Read-Host "Enter game folder (the one containing SM2.exe)" }
if (-not $GameDir) { throw "Game folder not found." }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameRoot $GameDir) -and (Test-GameRoot (Split-Path -Parent $GameDir))) { $GameDir = Split-Path -Parent $GameDir }
if (-not (Test-GameRoot $GameDir)) { throw "Not a valid Smurfs 2 install: $GameDir" }
if (@(Get-Process -Name "SM2-Win64-Shipping", "SM2" -ErrorAction SilentlyContinue | Where-Object { -not $_.Path -or $_.Path -like "$GameDir*" }).Count -gt 0) {
    throw "Close the game first."
}

$paks = Join-Path $GameDir "SM2\Content\Paks"
$dst = Join-Path $paks $PakName
$manifestPath = Join-Path $paks $ManifestName
$man = $null
if (Test-Path $manifestPath) { try { $man = Get-Content $manifestPath -Raw | ConvertFrom-Json } catch {} }

if (Test-Path $dst) {
    $cur = (Get-FileHash $dst -Algorithm SHA256).Hash
    if ($man -and $man.pak_sha256 -eq $cur) {
        Remove-Item $dst -Force
        Write-Host "Removed $PakName"
    } elseif ($man) {
        Write-Host "$PakName was modified after install (not ours). Left in place." -ForegroundColor Yellow
    } else {
        Write-Host "No install record found; $PakName left in place." -ForegroundColor Yellow
    }
}

if ($man -and $man.other_pak_backup) {
    $b = Join-Path $paks $man.other_pak_backup
    if ((Test-Path $b) -and -not (Test-Path $dst)) {
        Move-Item $b $dst
        Write-Host "Restored previous $PakName"
    }
}

if (Test-Path $manifestPath) { Remove-Item $manifestPath -Force }
Write-Host "Vietnamese pack uninstalled. Game files and saves were never modified." -ForegroundColor Green
