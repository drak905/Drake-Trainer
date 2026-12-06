# The Smurfs 2 - The Prisoner of the Green Stone - Trainer Uninstaller. Run via Uninstall.bat.
param([Parameter(Position=0)][string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$ModName = "SM2_Trainer"
$ManifestName = "SM2_Trainer_install.json"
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

Write-Host "=== The Smurfs 2: Green Stone - Trainer - uninstall ===" -ForegroundColor Cyan
if (-not $GameDir) { $GameDir = Find-GameDir }
if (-not $GameDir -and -not $Quiet) { $GameDir = Read-Host "Enter game folder (the one containing SM2.exe)" }
if (-not $GameDir) { throw "Game folder not found." }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameRoot $GameDir) -and (Test-GameRoot (Split-Path -Parent $GameDir))) { $GameDir = Split-Path -Parent $GameDir }
if (-not (Test-GameRoot $GameDir)) { throw "Not a valid Smurfs 2 install: $GameDir" }

if (@(Get-Process -Name "SM2-Win64-Shipping", "SM2" -ErrorAction SilentlyContinue | Where-Object { -not $_.Path -or $_.Path -like "$GameDir*" }).Count -gt 0) {
    throw "Close The Smurfs 2 first."
}

$win64 = Join-Path $GameDir "SM2\Binaries\Win64"
$ue4ssDir = Join-Path $win64 "ue4ss"
$modsDir = Join-Path $ue4ssDir "Mods"
$manifestPath = Join-Path $ue4ssDir $ManifestName
$man = $null
if (Test-Path $manifestPath) { try { $man = Get-Content $manifestPath -Raw | ConvertFrom-Json } catch {} }

# Remove SM2_Trainer mod directory
$dstMod = Join-Path $modsDir $ModName
if (Test-Path $dstMod) {
    Remove-Item $dstMod -Recurse -Force
    Write-Host "Removed mod folder: $dstMod"
}

# Remove SM2_Trainer entry from mods.txt (and mods.json if present)
$modsTxt = Join-Path $modsDir "mods.txt"
$otherModsInTxt = @()
if (Test-Path $modsTxt) {
    $lines = @(Get-Content $modsTxt -ErrorAction SilentlyContinue)
    $keep = @()
    foreach ($ln in $lines) {
        if ($ln -match '^\s*SM2_Trainer\s*:') { continue }
        if ($ln -match '^\s*Keybinds\s*:' -and $man -and $man.added_keybinds -eq $true) { continue }
        $keep += $ln
        if ($ln -match '^\s*[^;#\s][^:]*:\s*1\b') { $otherModsInTxt += $ln }
    }
    if (($man -and $man.created_mods_txt -eq $true -and $otherModsInTxt.Count -eq 0) -or ($keep | Where-Object { $_.Trim() -ne "" }).Count -eq 0) {
        Remove-Item $modsTxt -Force
    } else {
        $keep | Set-Content $modsTxt -Encoding Ascii
    }
}

$modsJson = Join-Path $modsDir "mods.json"
if (Test-Path $modsJson) {
    try {
        $arr = @(Get-Content $modsJson -Raw | ConvertFrom-Json)
        $arr = @($arr | Where-Object { $_.mod_name -ne $ModName })
        ConvertTo-Json -InputObject $arr -Depth 4 | Set-Content $modsJson -Encoding Ascii
    } catch {}
}

# Remove shared UE4SS loader ONLY if we installed it and no other UE4SS mods remain
$otherModDirs = @()
if (Test-Path $modsDir) {
    $otherModDirs = @(Get-ChildItem $modsDir -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -notin @("shared", $ModName) })
}
if ($otherModDirs.Count -eq 0 -and $otherModsInTxt.Count -eq 0 -and ($man -eq $null -or $man.created_loader -eq $true)) {
    foreach ($rel in @("dwmapi.dll")) {
        $p = Join-Path $win64 $rel
        if (Test-Path $p) {
            if (-not $man -or -not $man.loader_hashes -or $man.loader_hashes.$rel -eq (Get-FileHash $p -Algorithm SHA256).Hash) {
                Remove-Item $p -Force
            }
        }
    }
    foreach ($lf in @("UE4SS.dll", "UE4SS-settings.ini", "LICENSE")) {
        $p = Join-Path $ue4ssDir $lf
        $key = "ue4ss\$lf"
        if (Test-Path $p) {
            if (-not $man -or -not $man.loader_hashes -or $man.loader_hashes.$key -eq (Get-FileHash $p -Algorithm SHA256).Hash) {
                Remove-Item $p -Force
            }
        }
    }
    Remove-Item (Join-Path $ue4ssDir "UE4SS.log") -Force -ErrorAction SilentlyContinue
} else {
    Write-Host "Other UE4SS mods remain; kept shared UE4SS loader intact." -ForegroundColor Yellow
}

if (Test-Path $manifestPath) { Remove-Item $manifestPath -Force }
# Clean empty ue4ss\Mods and ue4ss directories
foreach ($d in @($modsDir, $ue4ssDir)) {
    if ((Test-Path $d) -and @(Get-ChildItem $d -Force -ErrorAction SilentlyContinue).Count -eq 0) {
        Remove-Item $d -Force
    }
}

Write-Host "Trainer uninstalled cleanly. Original game files and saves were never modified." -ForegroundColor Green
