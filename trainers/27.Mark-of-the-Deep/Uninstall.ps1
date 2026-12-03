# Mark of the Deep Trainer - uninstaller. Run via Uninstall.bat.
# Removes only what the trainer added. The UE4SS loader is kept while another mod (for example the Vietnamese pack) still uses it.
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$ExeRel = "MarkOfTheDeep\Binaries\Win64\MarkOfTheDeep-Win64-Shipping.exe"
function Test-GameDir([string]$d) { return ($d -and (Test-Path (Join-Path $d $ExeRel))) }
function Find-GameDir {
    $cands = New-Object System.Collections.ArrayList
    $man = Join-Path $env:ProgramData "Epic\EpicGamesLauncher\Data\Manifests"
    if (Test-Path $man) {
        foreach ($f in Get-ChildItem $man -Filter *.item -ErrorAction SilentlyContinue) {
            try {
                $j = Get-Content $f.FullName -Raw | ConvertFrom-Json
                if (("$($j.DisplayName)" -match "Mark of the Deep") -or ("$($j.LaunchExecutable)" -match "MarkOfTheDeep")) { [void]$cands.Add("$($j.InstallLocation)") }
            } catch {}
        }
    }
    $dat = Join-Path $env:ProgramData "Epic\UnrealEngineLauncher\LauncherInstalled.dat"
    if (Test-Path $dat) {
        try { foreach ($e in (Get-Content $dat -Raw | ConvertFrom-Json).InstallationList) { if ("$($e.InstallLocation)" -match "Mark.?of.?the.?Deep") { [void]$cands.Add("$($e.InstallLocation)") } } } catch {}
    }
    foreach ($c in $cands) { if (Test-GameDir $c) { return $c } }
    $roots = @("Epic Games", "EpicGames", "Program Files\Epic Games", "Program Files (x86)\Epic Games", "Games\Epic Games", "Games\EpicGames", "Games")
    foreach ($drv in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Used -ne $null })) {
        foreach ($r in $roots) {
            $base = Join-Path $drv.Root $r
            if (Test-Path $base) { foreach ($d in Get-ChildItem $base -Directory -ErrorAction SilentlyContinue) { if (Test-GameDir $d.FullName) { return $d.FullName } } }
        }
    }
    return $null
}
function Remove-ModEntries([string]$modsDir, [string[]]$names) {
    $txt = Join-Path $modsDir "mods.txt"
    if (Test-Path $txt) {
        $lines = @(Get-Content $txt | Where-Object {
            $l = $_; ($l.Trim() -ne "") -and -not ($names | Where-Object { $l -match ('^\s*' + [regex]::Escape($_) + '\s*:') })
        })
        Set-Content $txt (($lines -join "`r`n") + "`r`n") -NoNewline -Encoding ASCII
    }
    $json = Join-Path $modsDir "mods.json"
    if (Test-Path $json) {
        try {
            $parts = @()
            foreach ($e in (Get-Content $json -Raw | ConvertFrom-Json)) {
                if ($e.mod_name -and ($names -notcontains $e.mod_name)) {
                    $parts += ('{"mod_name":"' + $e.mod_name + '","mod_enabled":' + $(if ($e.mod_enabled) { "true" } else { "false" }) + '}')
                }
            }
            Set-Content $json ("[" + ($parts -join ",") + "]") -Encoding ASCII
        } catch {}
    }
}

Write-Host "=== Mark of the Deep Trainer - uninstall ===" -ForegroundColor Cyan
if (-not $GameDir) { $GameDir = Find-GameDir }
if (-not $GameDir -and -not $Quiet) { $GameDir = Read-Host "Enter the game folder (the one containing MarkOfTheDeep.exe)" }
if (-not $GameDir) { throw "Game folder not found." }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "Not a Mark of the Deep install: $(Join-Path $GameDir $ExeRel) not found" }
$win64 = Join-Path $GameDir "MarkOfTheDeep\Binaries\Win64"
if (Get-Process -Name "MarkOfTheDeep-Win64-Shipping" -ErrorAction SilentlyContinue) { throw "Close the game first." }
$manifestPath = Join-Path $win64 "MOTD_Trainer_install.json"
if (-not (Test-Path $manifestPath)) { throw "No MOTD_Trainer_install.json in $win64 - nothing of ours to remove." }
$m = Get-Content $manifestPath -Raw | ConvertFrom-Json
$weLoader = [bool]$m.we_installed_loader
$loaderBackup = $m.loader_backup

$modsDir = Join-Path $win64 "ue4ss\Mods"
$trainer = Join-Path $modsDir "MOTD_Trainer"
if (Test-Path $trainer) { Remove-Item $trainer -Recurse -Force; Write-Host "removed MOTD_Trainer mod" }
Remove-ModEntries $modsDir @("MOTD_Trainer")
Get-ChildItem $win64 -Filter "MOTD_Trainer_config_previous_*.lua" -ErrorAction SilentlyContinue | ForEach-Object { Remove-Item $_.FullName -Force; Write-Host "removed $($_.Name)" }

# the loader goes only if we put it there and no other mod needs it (the stock mods UE4SS ships with are not "other mods")
$stock = @("shared", "Keybinds", "BPML_GenericFunctions", "BPModLoaderMod", "CheatManagerEnablerMod", "ConsoleCommandsMod", "ConsoleEnablerMod", "LineTraceMod", "SplitScreenMod")
$others = @()
if (Test-Path $modsDir) { $others = @(Get-ChildItem $modsDir -Directory | Where-Object { $stock -notcontains $_.Name }) }
if ($weLoader -and $others.Count -eq 0) {
    foreach ($n in @("dwmapi.dll", "ue4ss")) { $p = Join-Path $win64 $n; if (Test-Path $p) { Remove-Item $p -Recurse -Force; Write-Host "removed $n" } }
    if ($loaderBackup -and (Test-Path $loaderBackup)) {
        foreach ($n in @("dwmapi.dll", "ue4ss")) {
            $b = Join-Path $loaderBackup $n
            if (Test-Path $b) { Move-Item $b (Join-Path $win64 $n); Write-Host "restored previous $n" }
        }
        Remove-Item $loaderBackup -Recurse -Force -ErrorAction SilentlyContinue
    }
} elseif ($weLoader) {
    Write-Host "Keeping the UE4SS loader - other mods still use it: $($others.Name -join ', ')"
    # hand the loader over to the Vietnamese pack so ITS uninstaller cleans it up later
    $viMan = Join-Path $win64 "MOTD_Vietnamese_install.json"
    if (Test-Path $viMan) {
        try {
            $vm = Get-Content $viMan -Raw | ConvertFrom-Json
            if ($vm.PSObject.Properties.Name -contains "we_installed_loader" -and -not [bool]$vm.we_installed_loader) {
                $vm.we_installed_loader = $true
                if ($loaderBackup) { $vm.loader_backup = $loaderBackup }
                $vm | ConvertTo-Json -Depth 4 | Set-Content $viMan -Encoding ASCII
                Write-Host "(loader ownership handed to the Vietnamese pack)"
            }
        } catch {}
    }
}
Remove-Item $manifestPath -Force
Write-Host "Uninstalled. Game files were never modified; save files are untouched." -ForegroundColor Green
