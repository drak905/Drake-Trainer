# The Smurfs 2 - The Prisoner of the Green Stone - Trainer v1.0.0 Installer (PowerShell 5.1+). Run via Install.bat.
param([Parameter(Position=0)][string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$Version = "1.0.0"
$ModName = "SM2_Trainer"
$ManifestName = "SM2_Trainer_install.json"
$ExeRel = "SM2\Binaries\Win64\SM2-Win64-Shipping.exe"
$ExpectedExeSha = "4ED48419012931D0FD90F651A9BD24518D0F16839C7851C053BBEAFA2F3D49C0"

$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$payLoader = Join-Path $here "payload\loader"
$payMod = Join-Path $here "payload\mod\$ModName"

function Test-GameRoot([string]$p) { return ($p -and (Test-Path (Join-Path $p $ExeRel))) }

function Find-GameDir {
    $cands = @()
    # 1) GOG Galaxy registry keys (Game ID 1906012961)
    foreach ($rk in @(
        "HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1906012961",
        "HKLM:\SOFTWARE\GOG.com\Games\1906012961"
    )) {
        try {
            $v = (Get-ItemProperty $rk -ErrorAction Stop).path
            if ($v) { $cands += $v.TrimEnd('\') }
        } catch {}
    }
    # 2) Epic launcher manifests (*.item)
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
    # 3) Common library folders across all fixed drives
    $names = @(
        "GOGGalaxy", "GOG Games", "Program Files\GOG Galaxy\Games", "Program Files (x86)\GOG Galaxy\Games",
        "SteamLibrary\steamapps\common", "Program Files (x86)\Steam\steamapps\common", "Program Files\Steam\steamapps\common",
        "EpicGames", "Epic Games", "Program Files\Epic Games", "Games", "Games\GOG", "Games\EpicGames"
    )
    foreach ($drv in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
        foreach ($n in $names) {
            $base = Join-Path $drv.Root $n
            if (Test-Path $base) {
                foreach ($sub in Get-ChildItem $base -Directory -ErrorAction SilentlyContinue) {
                    if (Test-GameRoot $sub.FullName) { return $sub.FullName }
                }
            }
        }
    }
    return $null
}

Write-Host "=== The Smurfs 2: Green Stone - Trainer v$Version - install ===" -ForegroundColor Cyan
if (-not (Test-Path (Join-Path $payLoader "dwmapi.dll")) -or -not (Test-Path (Join-Path $payMod "Scripts\main.lua"))) {
    throw "Installer payload files are missing. Unzip the complete archive before running Install.bat."
}
if (-not $GameDir) { $GameDir = Find-GameDir }
if (-not $GameDir -and -not $Quiet) {
    $GameDir = Read-Host "Could not auto-detect game folder. Drag or paste the folder containing SM2.exe"
}
if (-not $GameDir) { throw "Game folder not found. Run: Install.bat -GameDir ""E:\GOGGalaxy\The Smurfs 2 - The Prisoner of the Green Stone""" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameRoot $GameDir) -and (Test-GameRoot (Split-Path -Parent $GameDir))) { $GameDir = Split-Path -Parent $GameDir }
if (-not (Test-GameRoot $GameDir)) { throw "Not a valid Smurfs 2 install ($ExeRel not found under $GameDir)." }

if (@(Get-Process -Name "SM2-Win64-Shipping", "SM2" -ErrorAction SilentlyContinue | Where-Object { -not $_.Path -or $_.Path -like "$GameDir*" }).Count -gt 0) {
    throw "Close The Smurfs 2 first, then run Install.bat again."
}

$win64 = Join-Path $GameDir "SM2\Binaries\Win64"
$exe = Join-Path $GameDir $ExeRel
$exeSha = (Get-FileHash $exe -Algorithm SHA256).Hash
if ($exeSha -ne $ExpectedExeSha) {
    Write-Host "Warning: game executable hash ($exeSha) differs from tested GOG v1.03.01 ($ExpectedExeSha). Continuing anyway." -ForegroundColor Yellow
}

$ue4ssDir = Join-Path $win64 "ue4ss"
$modsDir = Join-Path $ue4ssDir "Mods"
$manifestPath = Join-Path $ue4ssDir $ManifestName
$dstDwm = Join-Path $win64 "dwmapi.dll"
$dstUe4ss = Join-Path $ue4ssDir "UE4SS.dll"
$srcDwm = Join-Path $payLoader "dwmapi.dll"
$srcDwmSha = (Get-FileHash $srcDwm -Algorithm SHA256).Hash

$prevMan = $null
if (Test-Path $manifestPath) { try { $prevMan = Get-Content $manifestPath -Raw | ConvertFrom-Json } catch {} }

# Check for foreign dwmapi.dll before touching loader
if ((Test-Path $dstDwm) -and -not (Test-Path $dstUe4ss)) {
    $curDwmSha = (Get-FileHash $dstDwm -Algorithm SHA256).Hash
    if ($curDwmSha -ne $srcDwmSha) {
        throw "Found an existing non-UE4SS dwmapi.dll in $win64 ($curDwmSha). Remove or back it up manually before installing."
    }
}

$createdLoader = $false
if (-not (Test-Path $dstDwm) -or -not (Test-Path $dstUe4ss)) {
    $createdLoader = $true
} elseif ($prevMan -and $prevMan.created_loader -eq $true) {
    $createdLoader = $true
}

New-Item -ItemType Directory -Force $ue4ssDir, $modsDir | Out-Null
$installedFiles = @()

if (-not (Test-Path $dstDwm)) {
    Copy-Item $srcDwm $dstDwm -Force
    if ((Get-FileHash $dstDwm -Algorithm SHA256).Hash -ne $srcDwmSha) { throw "SHA-256 verification failed on dwmapi.dll" }
}
$installedFiles += $dstDwm

foreach ($lf in @("LICENSE", "UE4SS-settings.ini", "UE4SS.dll")) {
    $s = Join-Path $payLoader "ue4ss\$lf"
    $d = Join-Path $ue4ssDir $lf
    $ss = (Get-FileHash $s -Algorithm SHA256).Hash
    if (-not (Test-Path $d)) {
        Copy-Item $s $d -Force
        if ((Get-FileHash $d -Algorithm SHA256).Hash -ne $ss) { throw "SHA-256 verification failed on ue4ss\$lf" }
    }
}

# Copy SM2_Trainer mod files and verify hashes
$dstMod = Join-Path $modsDir $ModName
New-Item -ItemType Directory -Force "$dstMod\Scripts" | Out-Null
$modHashes = [ordered]@{}
foreach ($f in (Get-ChildItem $payMod -Recurse -File)) {
    $rel = $f.FullName.Substring($payMod.Length).TrimStart('\')
    $dst = Join-Path $dstMod $rel
    New-Item -ItemType Directory -Force (Split-Path -Parent $dst) | Out-Null
    Copy-Item $f.FullName $dst -Force
    $s1 = (Get-FileHash $f.FullName -Algorithm SHA256).Hash
    $s2 = (Get-FileHash $dst -Algorithm SHA256).Hash
    if ($s1 -ne $s2) { throw "Hash check failed on $rel" }
    $modHashes[$rel] = $s2
}

# Coexistence merge in mods.txt (preserve any other UE4SS mods)
$modsTxt = Join-Path $modsDir "mods.txt"
$createdModsTxt = -not (Test-Path $modsTxt)
$lines = @()
if (-not $createdModsTxt) {
    $lines = @(Get-Content $modsTxt -ErrorAction SilentlyContinue)
}
$hasMod = $false
$hasKb = $false
$outLines = @()
foreach ($ln in $lines) {
    if ($ln -match '^\s*SM2_Trainer\s*:') {
        $outLines += "SM2_Trainer : 1"
        $hasMod = $true
    } elseif ($ln -match '^\s*Keybinds\s*:') {
        $outLines += "Keybinds : 1"
        $hasKb = $true
    } else {
        $outLines += $ln
    }
}
if (-not $hasMod) { $outLines += "SM2_Trainer : 1" }
if (-not $hasKb) { $outLines += "Keybinds : 1" }
$outLines | Set-Content $modsTxt -Encoding Ascii

# Update mods.json if an existing one is present
$modsJson = Join-Path $modsDir "mods.json"
if (Test-Path $modsJson) {
    try {
        $arr = @(Get-Content $modsJson -Raw | ConvertFrom-Json)
        $arr = @($arr | Where-Object { $_.mod_name -ne $ModName })
        $arr += [pscustomobject]@{ mod_name = $ModName; mod_enabled = $true }
        ConvertTo-Json -InputObject $arr -Depth 4 | Set-Content $modsJson -Encoding Ascii
    } catch {}
}

$manifest = [ordered]@{
    trainer         = "$ModName $Version"
    installed       = (Get-Date).ToString("s")
    game_dir        = $GameDir
    game_exe_sha256 = $exeSha
    created_loader  = $createdLoader
    created_mods_txt = $(if ($prevMan -and $prevMan.created_mods_txt -eq $true) { $true } else { $createdModsTxt })
    added_keybinds  = $(if ($prevMan -and $null -ne $prevMan.added_keybinds) { $prevMan.added_keybinds } else { -not $hasKb })
    loader_hashes   = [ordered]@{
        "dwmapi.dll"               = (Get-FileHash (Join-Path $payLoader "dwmapi.dll") -Algorithm SHA256).Hash
        "ue4ss\UE4SS.dll"          = (Get-FileHash (Join-Path $payLoader "ue4ss\UE4SS.dll") -Algorithm SHA256).Hash
        "ue4ss\UE4SS-settings.ini" = (Get-FileHash (Join-Path $payLoader "ue4ss\UE4SS-settings.ini") -Algorithm SHA256).Hash
        "ue4ss\LICENSE"            = (Get-FileHash (Join-Path $payLoader "ue4ss\LICENSE") -Algorithm SHA256).Hash
    }
    mod_files       = $modHashes
}
$manifest | ConvertTo-Json -Depth 4 | Set-Content $manifestPath -Encoding Ascii

Write-Host "Game folder : $GameDir"
Write-Host "Trainer mod : $dstMod"
Write-Host "Installed The Smurfs 2 Trainer v$Version successfully!" -ForegroundColor Green
Write-Host "Keys: F1 God | F2 +Crystals | F3 Unlim Crystals | F4 Unlim Jump | F5 Speed | F6 Item ESP | F7 OHK | F8 No Overheat | F9 Full Heal | F10 Kill Nearby | F11/Ins Hide Menu"
