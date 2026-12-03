# Mark of the Deep Trainer - installer (PowerShell 5.1+). Run via Install.bat.
#   Install.bat                         auto-detect the Epic Games install
#   Install.bat -GameDir "E:\Games\MarkoftheDeep"
# Safe next to other UE4SS mods (for example the Vietnamese pack): only MOTD_Trainer is touched, the UE4SS loader is installed
# only when it is missing, and mods.txt / mods.json are merged, never replaced. No game file is modified.
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$TrainerVersion = "1.0.0"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$payload = Join-Path $here "payload"
$KnownExeSha = "AAC3F02DA980C8C17B709AB725994CA94DD04E560AFC67E20167761C7CA5EDF7"   # shipping exe the trainer was verified on (UE 5.6.1, 2026-06-02 build)
$ExeRel = "MarkOfTheDeep\Binaries\Win64\MarkOfTheDeep-Win64-Shipping.exe"

function Test-GameDir([string]$d) { return ($d -and (Test-Path (Join-Path $d $ExeRel))) }

function Find-GameDir {
    $cands = New-Object System.Collections.ArrayList
    # 1. Epic launcher manifests (one .item per installed game)
    $man = Join-Path $env:ProgramData "Epic\EpicGamesLauncher\Data\Manifests"
    if (Test-Path $man) {
        foreach ($f in Get-ChildItem $man -Filter *.item -ErrorAction SilentlyContinue) {
            try {
                $j = Get-Content $f.FullName -Raw | ConvertFrom-Json
                if (("$($j.DisplayName)" -match "Mark of the Deep") -or ("$($j.LaunchExecutable)" -match "MarkOfTheDeep")) { [void]$cands.Add("$($j.InstallLocation)") }
            } catch {}
        }
    }
    # 2. LauncherInstalled.dat
    $dat = Join-Path $env:ProgramData "Epic\UnrealEngineLauncher\LauncherInstalled.dat"
    if (Test-Path $dat) {
        try { foreach ($e in (Get-Content $dat -Raw | ConvertFrom-Json).InstallationList) { if ("$($e.InstallLocation)" -match "Mark.?of.?the.?Deep") { [void]$cands.Add("$($e.InstallLocation)") } } } catch {}
    }
    foreach ($c in $cands) { if (Test-GameDir $c) { return $c } }
    # 3. usual Epic library folders on every fixed drive: every sub folder that holds the shipping exe (the folder name may be custom)
    $roots = @("Epic Games", "EpicGames", "Program Files\Epic Games", "Program Files (x86)\Epic Games", "Games\Epic Games", "Games\EpicGames", "Games")
    foreach ($drv in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Used -ne $null })) {
        foreach ($r in $roots) {
            $base = Join-Path $drv.Root $r
            if (Test-Path $base) {
                foreach ($d in Get-ChildItem $base -Directory -ErrorAction SilentlyContinue) { if (Test-GameDir $d.FullName) { return $d.FullName } }
            }
        }
    }
    return $null
}

# --- mods.txt / mods.json merge helpers (keep other mods and their order) ---------------------------------
function Set-ModsTxt([string]$path, [string[]]$names) {
    $lines = @(); if (Test-Path $path) { $lines = @(Get-Content $path | Where-Object { $_.Trim() -ne "" }) }
    foreach ($n in $names) {
        $pat = '^\s*' + [regex]::Escape($n) + '\s*:'
        $idx = -1
        for ($i = 0; $i -lt $lines.Count; $i++) { if ($lines[$i] -match $pat) { $idx = $i; break } }
        if ($idx -ge 0) { $lines[$idx] = "$n : 1" }
        else {
            # a language pack wants to run after the other mods: insert before it
            $vi = -1
            for ($i = 0; $i -lt $lines.Count; $i++) { if ($lines[$i] -match '^\s*MOTD_Vietnamese\s*:') { $vi = $i; break } }
            if ($vi -ge 0) { $head = @(); if ($vi -gt 0) { $head = @($lines[0..($vi - 1)]) }; $lines = $head + @("$n : 1") + @($lines[$vi..($lines.Count - 1)]) }
            else { $lines = @($lines) + @("$n : 1") }
        }
    }
    Set-Content $path (($lines -join "`r`n") + "`r`n") -NoNewline -Encoding ASCII
}
# mods.json is only merged when it already exists (UE4SS 4.0.0 reads mods.txt; creating a mods.json here could hide other mods)
function Set-ModsJson([string]$path, [string[]]$names) {
    if (-not (Test-Path $path)) { return }
    $entries = New-Object System.Collections.ArrayList
    try {
        foreach ($e in (Get-Content $path -Raw | ConvertFrom-Json)) {
            if ($e.mod_name) { [void]$entries.Add(@($e.mod_name, [bool]$e.mod_enabled)) }
        }
    } catch { return }
    foreach ($n in $names) {
        $found = $false
        for ($i = 0; $i -lt $entries.Count; $i++) { if ($entries[$i][0] -eq $n) { $entries[$i] = @($n, $true); $found = $true } }
        if (-not $found) {
            $vi = -1
            for ($i = 0; $i -lt $entries.Count; $i++) { if ($entries[$i][0] -eq "MOTD_Vietnamese") { $vi = $i; break } }
            if ($vi -ge 0) { $entries.Insert($vi, @($n, $true)) } else { [void]$entries.Add(@($n, $true)) }
        }
    }
    $parts = @()
    foreach ($e in $entries) { $parts += ('{"mod_name":"' + $e[0] + '","mod_enabled":' + $(if ($e[1]) { "true" } else { "false" }) + '}') }
    Set-Content $path ("[" + ($parts -join ",") + "]") -Encoding ASCII
}

Write-Host "=== Mark of the Deep Trainer v$TrainerVersion - install ===" -ForegroundColor Cyan
if (-not $GameDir) { $GameDir = Find-GameDir }
if (-not $GameDir -and -not $Quiet) {
    Write-Host "Could not find the Epic Games install automatically."
    try {
        Add-Type -AssemblyName System.Windows.Forms
        $dlg = New-Object System.Windows.Forms.FolderBrowserDialog
        $dlg.Description = "Select the Mark of the Deep folder (the one that contains MarkOfTheDeep.exe)"
        if ($dlg.ShowDialog() -eq "OK") { $GameDir = $dlg.SelectedPath }
    } catch {}
    if (-not $GameDir) { $GameDir = Read-Host "Enter the game folder (the one containing MarkOfTheDeep.exe)" }
}
if (-not $GameDir) { throw "Game folder not found. Re-run: Install.bat -GameDir ""D:\Epic Games\MarkoftheDeep""" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "Not a Mark of the Deep install: $(Join-Path $GameDir $ExeRel) not found" }
$win64 = Join-Path $GameDir "MarkOfTheDeep\Binaries\Win64"
$exe = Join-Path $GameDir $ExeRel
if (Get-Process -Name "MarkOfTheDeep-Win64-Shipping" -ErrorAction SilentlyContinue) { throw "Close the game first, then run the installer again." }

$sha = (Get-FileHash $exe -Algorithm SHA256).Hash
Write-Host "Game folder : $GameDir"
Write-Host "Game exe    : $sha"
if ($sha -ne $KnownExeSha) {
    Write-Host "NOTE: this game build differs from the one the trainer was tested on (the trainer calls the game's own functions by name, so it may still work)." -ForegroundColor Yellow
}

$ue4ss = Join-Path $win64 "ue4ss"
$dll = Join-Path $win64 "dwmapi.dll"
$modsDir = Join-Path $ue4ss "Mods"
$manifestPath = Join-Path $win64 "MOTD_Trainer_install.json"
$stamp = Get-Date -Format "yyyyMMdd_HHmmss"

# what did an earlier install of this trainer record?
$old = $null
if (Test-Path $manifestPath) { try { $old = Get-Content $manifestPath -Raw | ConvertFrom-Json } catch {} }
$weInstalledLoader = $false
$loaderBackup = $null
$loaderCopied = $false
if ($old -and ($old.PSObject.Properties.Name -contains "we_installed_loader")) { $weInstalledLoader = [bool]$old.we_installed_loader; $loaderBackup = $old.loader_backup }

# --- 1. UE4SS loader (only when missing) -----------------------------------------------------------------
if (-not (Test-Path $ue4ss) -and -not (Test-Path $dll)) {
    Copy-Item (Join-Path $payload "loader\dwmapi.dll") $win64 -Force
    Copy-Item (Join-Path $payload "loader\ue4ss") $win64 -Recurse -Force
    $weInstalledLoader = $true; $loaderCopied = $true
    Write-Host "UE4SS loader installed."
} elseif ((Test-Path $dll) -and -not (Test-Path $ue4ss)) {
    $loaderBackup = Join-Path $win64 "_MOTD_Trainer_backup_$stamp"; New-Item -ItemType Directory -Force $loaderBackup | Out-Null
    Move-Item $dll (Join-Path $loaderBackup "dwmapi.dll")
    Copy-Item (Join-Path $payload "loader\dwmapi.dll") $win64 -Force
    Copy-Item (Join-Path $payload "loader\ue4ss") $win64 -Recurse -Force
    $weInstalledLoader = $true; $loaderCopied = $true
    Write-Host "Foreign dwmapi.dll backed up to $loaderBackup; UE4SS loader installed."
} else {
    Write-Host "UE4SS already present (another pack) - adding the trainer to it; other mods and the loader settings are left alone."
}
New-Item -ItemType Directory -Force $modsDir | Out-Null

# --- 2. the mod ----------------------------------------------------------------------------------------------
$trainerDst = Join-Path $modsDir "MOTD_Trainer"
$cfgDst = Join-Path $trainerDst "Scripts\config.lua"
$cfgSrc = Join-Path $payload "mod\MOTD_Trainer\Scripts\config.lua"
if ((Test-Path $cfgDst) -and ((Get-FileHash $cfgDst).Hash -ne (Get-FileHash $cfgSrc).Hash)) {
    $keep = Join-Path $win64 "MOTD_Trainer_config_previous_$stamp.lua"
    Copy-Item $cfgDst $keep -Force
    Write-Host "Previous config.lua saved as $keep (copy your edits over if you had any)"
}
Copy-Item (Join-Path $payload "mod\MOTD_Trainer") $modsDir -Recurse -Force
Set-ModsTxt (Join-Path $modsDir "mods.txt") @("MOTD_Trainer")
Set-ModsJson (Join-Path $modsDir "mods.json") @("MOTD_Trainer")

# --- 3. manifest + verification --------------------------------------------------------------------------------
$modRoot = Join-Path $payload "mod"
$files = @(Get-ChildItem (Join-Path $modRoot "MOTD_Trainer") -Recurse -File | ForEach-Object { "ue4ss\Mods\" + $_.FullName.Substring($modRoot.Length + 1) })
$m = [ordered]@{
    trainer = "MOTD_Trainer $TrainerVersion"; installed = (Get-Date).ToString("s"); game_exe_sha256 = $sha
    we_installed_loader = $weInstalledLoader; loader_backup = $(if ($loaderBackup -and (Test-Path $loaderBackup)) { $loaderBackup } else { $null })
    files = $files
}
$m | ConvertTo-Json -Depth 4 | Set-Content -Path $manifestPath -Encoding ASCII

$bad = 0
foreach ($f in (Get-ChildItem (Join-Path $modRoot "MOTD_Trainer") -Recurse -File)) {
    $rel = $f.FullName.Substring($modRoot.Length + 1)
    $b = Join-Path $modsDir $rel
    if (-not (Test-Path $b) -or (Get-FileHash $f.FullName).Hash -ne (Get-FileHash $b).Hash) { Write-Host "MISMATCH: $rel" -ForegroundColor Red; $bad++ }
}
if ($loaderCopied) {
    foreach ($rel in @("dwmapi.dll", "ue4ss\UE4SS.dll")) {
        $a = Join-Path (Join-Path $payload "loader") $rel
        if ((Get-FileHash $a).Hash -ne (Get-FileHash (Join-Path $win64 $rel)).Hash) { Write-Host "MISMATCH: $rel" -ForegroundColor Red; $bad++ }
    }
}
if ($bad -ne 0) { throw "Verification failed for $bad file(s)." }
Write-Host "Installed OK ($($files.Count) trainer files verified)." -ForegroundColor Green
Write-Host "Start the game (from the Epic launcher, or MarkOfTheDeep-Win64-Shipping.exe) and load a save. About 10 s later the trainer panel appears at the left."
Write-Host "Keys: F1 God, F2 +Money, F3 Unlimited money/items, F4 Unlimited jump (press J), F5 Speed x2, F6 Full map, F7 Infinite SP, F8 Heal, F9 Unlock all, F10 Kill nearby, F11 hide panel. See README.md."
