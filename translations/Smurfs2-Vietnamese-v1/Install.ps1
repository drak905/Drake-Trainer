# The Smurfs 2 - The Prisoner of the Green Stone - Vietnamese Pack Installer (PowerShell 5.1+). Run via Install.bat.
param([Parameter(Position=0)][string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$Version = "1.0.0"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$PakName = "pakchunk99-WindowsNoEditor_P.pak"
$payloadPak = Join-Path $here "payload\$PakName"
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
    foreach ($md in @(
        (Join-Path $env:ProgramData "Epic\EpicGamesLauncher\Data\Manifests"),
        "$(try { Join-Path (Get-ItemProperty 'HKLM:\SOFTWARE\WOW6432Node\Epic Games\EpicGamesLauncher' -ErrorAction Stop).AppDataPath 'Manifests' } catch { '' })"
    )) {
        if ($md -and (Test-Path $md)) {
            foreach ($f in Get-ChildItem $md -Filter *.item -ErrorAction SilentlyContinue) {
                try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json; if ($j.InstallLocation) { $cands += $j.InstallLocation } } catch {}
            }
        }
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

Write-Host "=== The Smurfs 2: Green Stone - Vietnamese pack v$Version - install ===" -ForegroundColor Cyan
if (-not (Test-Path $payloadPak)) { throw "payload\$PakName is missing from this package. Unzip the whole archive first." }
if (-not $GameDir) { $GameDir = Find-GameDir }
if (-not $GameDir -and -not $Quiet) {
    $GameDir = Read-Host "Could not find The Smurfs 2. Enter the game folder (the one that contains SM2.exe)"
}
if (-not $GameDir) { throw "Game folder not found. Re-run: Install.bat -GameDir ""E:\GOGGalaxy\The Smurfs 2 - The Prisoner of the Green Stone""" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameRoot $GameDir) -and (Test-GameRoot (Split-Path -Parent $GameDir))) { $GameDir = Split-Path -Parent $GameDir }
if (-not (Test-GameRoot $GameDir)) { throw "Not a valid Smurfs 2 install: $ExeRel not found under $GameDir" }
if (@(Get-Process -Name "SM2-Win64-Shipping", "SM2" -ErrorAction SilentlyContinue | Where-Object { -not $_.Path -or $_.Path -like "$GameDir*" }).Count -gt 0) {
    throw "Close the game first, then run the installer again."
}

$paks = Join-Path $GameDir "SM2\Content\Paks"
if (-not (Test-Path (Join-Path $paks "pakchunk0-WindowsNoEditor.pak"))) { throw "Vanilla game paks not found in $paks" }

$exe = Join-Path $GameDir $ExeRel
$dst = Join-Path $paks $PakName
$manifestPath = Join-Path $paks $ManifestName
$ourSha = (Get-FileHash $payloadPak -Algorithm SHA256).Hash
$stamp = Get-Date -Format "yyyyMMdd_HHmmss"
$backup = $null

if (Test-Path $dst) {
    $cur = (Get-FileHash $dst -Algorithm SHA256).Hash
    if ($cur -ne $ourSha) {
        $isOurs = $false
        if (Test-Path $manifestPath) { try { $isOurs = ((Get-Content $manifestPath -Raw | ConvertFrom-Json).pak_sha256 -eq $cur) } catch {} }
        if (-not $isOurs) {
            $backup = "$PakName.bak_$stamp"
            Move-Item $dst (Join-Path $paks $backup)
            Write-Host "Backed up existing $PakName to $backup" -ForegroundColor Yellow
        }
    } elseif (Test-Path $manifestPath) {
        try { $backup = (Get-Content $manifestPath -Raw | ConvertFrom-Json).other_pak_backup } catch {}
    }
}

Copy-Item $payloadPak $dst -Force
$got = (Get-FileHash $dst -Algorithm SHA256).Hash
if ($got -ne $ourSha) { throw "Copy verification failed (SHA-256 mismatch)." }

$exeSha = (Get-FileHash $exe -Algorithm SHA256).Hash
$manifest = [ordered]@{
    pack             = "Smurfs2_Vietnamese $Version"
    installed        = (Get-Date).ToString("s")
    pak              = $PakName
    pak_sha256       = $ourSha
    game_exe_sha256  = $exeSha
    other_pak_backup = $backup
}
$manifest | ConvertTo-Json -Depth 3 | Set-Content $manifestPath -Encoding Ascii

Write-Host "Game folder : $GameDir"
Write-Host "Pak file    : $dst"
Write-Host "Installed Smurfs 2 Vietnamese pack v$Version successfully!" -ForegroundColor Green
Write-Host "Keep Options -> Language on Default (Mac Dinh) / English; the pack replaces English text with Vietnamese."
