# Mark of the Deep - Vietnamese language pack - installer (PowerShell 5.1+). Run via Install.bat.
#   Install.bat                          auto-detect the Epic Games install
#   Install.bat -GameDir "E:\EpicGames\MarkoftheDeepFLAf5"
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$Version = "1.0.0"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$payloadPak = Join-Path $here "payload\pakchunk99-Windows_P.pak"
$PakName = "pakchunk99-Windows_P.pak"
$ManifestName = "MOTD_Vietnamese_install.json"
$ExeRel = "MarkOfTheDeep\Binaries\Win64\MarkOfTheDeep-Win64-Shipping.exe"

function Test-GameRoot([string]$p) { return ($p -and (Test-Path (Join-Path $p $ExeRel))) }

function Find-GameDir {
    $cands = @()
    # 1) Epic launcher install manifests (*.item): InstallLocation of every installed game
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
    # 2) LauncherInstalled.dat
    $dat = Join-Path $env:ProgramData "Epic\UnrealEngineLauncher\LauncherInstalled.dat"
    if (Test-Path $dat) {
        try { foreach ($i in (Get-Content $dat -Raw | ConvertFrom-Json).InstallationList) { if ($i.InstallLocation) { $cands += $i.InstallLocation } } } catch {}
    }
    foreach ($c in ($cands | Select-Object -Unique)) { if (Test-GameRoot $c) { return $c } }
    # 3) common library folders on every fixed drive (the game folder has a .egstore folder)
    $names = @("EpicGames", "Epic Games", "Program Files\Epic Games", "Program Files (x86)\Epic Games", "Games", "Games\Epic Games", "Games\EpicGames")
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

Write-Host "=== Mark of the Deep - Vietnamese pack v$Version - install ===" -ForegroundColor Cyan
if (-not (Test-Path $payloadPak)) { throw "payload\$PakName is missing from this package. Unzip the whole package first." }
if (-not $GameDir) { $GameDir = Find-GameDir }
if (-not $GameDir -and -not $Quiet) { $GameDir = Read-Host "Could not find Mark of the Deep. Enter the game folder (the one that contains MarkOfTheDeep.exe)" }
if (-not $GameDir) { throw "Game folder not found. Re-run: Install.bat -GameDir ""D:\EpicGames\MarkoftheDeep""" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
# accept the inner "MarkOfTheDeep" folder too
if (-not (Test-GameRoot $GameDir) -and (Test-GameRoot (Split-Path -Parent $GameDir))) { $GameDir = Split-Path -Parent $GameDir }
if (-not (Test-GameRoot $GameDir)) { throw "Not a Mark of the Deep install: $ExeRel not found under $GameDir" }
if (@(Get-Process -Name "MarkOfTheDeep-Win64-Shipping", "MarkOfTheDeep" -ErrorAction SilentlyContinue | Where-Object { -not $_.Path -or $_.Path -like "$GameDir*" }).Count -gt 0) { throw "Close the game first, then run the installer again." }

$paks = Join-Path $GameDir "MarkOfTheDeep\Content\Paks"
if (-not (Test-Path (Join-Path $paks "pakchunk0-Windows.pak"))) { throw "Game paks not found in $paks" }
$exe = Join-Path $GameDir $ExeRel
Write-Host "Game folder : $GameDir"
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
            # somebody else's pakchunk99 file: keep it (a name ending in .bak is never loaded by the game)
            $backup = "$PakName.bak_$stamp"
            Move-Item $dst (Join-Path $paks $backup)
            Write-Host "Another pakchunk99-Windows_P.pak was found and kept as $backup" -ForegroundColor Yellow
        }
    } elseif (Test-Path $manifestPath) {
        # reinstall: keep the backup name from the first install
        try { $backup = (Get-Content $manifestPath -Raw | ConvertFrom-Json).other_pak_backup } catch {}
    }
}
Copy-Item $payloadPak $dst -Force
$got = (Get-FileHash $dst -Algorithm SHA256).Hash
if ($got -ne $ourSha) { throw "Copy verification failed (hash mismatch)." }

$exeSha = (Get-FileHash $exe -Algorithm SHA256).Hash
$manifest = [ordered]@{
    pack = "MOTD_Vietnamese $Version"; installed = (Get-Date).ToString("s"); pak = $PakName; pak_sha256 = $ourSha
    game_exe_sha256 = $exeSha; other_pak_backup = $backup
}
$manifest | ConvertTo-Json -Depth 3 | Set-Content $manifestPath -Encoding ASCII

# the pack replaces the English text, so the game language must be English (read only, never changed)
$ini = Join-Path $env:LOCALAPPDATA "MarkOfTheDeep\Saved\Config\Windows\GameUserSettings.ini"
if (Test-Path $ini) {
    $lang = Select-String -Path $ini -Pattern '^\s*Language\s*=\s*(.+)$' | Select-Object -First 1
    if ($lang -and $lang.Matches[0].Groups[1].Value.Trim() -notmatch '^en') {
        Write-Host "NOTE: the game language is set to '$($lang.Matches[0].Groups[1].Value.Trim())'. Set Options > Language to English to see Vietnamese." -ForegroundColor Yellow
    }
}
Write-Host "Vietnamese pack installed OK ($PakName, SHA-256 verified)." -ForegroundColor Green
Write-Host "Start the game from the Epic Games launcher. Keep Options > Language on English: the pack replaces the English text with Vietnamese."
Write-Host "If the Epic launcher shows the game as 'needs repair', see README.md (Epic notes)."
