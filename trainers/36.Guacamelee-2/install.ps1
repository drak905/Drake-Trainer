# Guacamelee! 2 - Trainer installer. Safe to re-run.
# Copies dinput8.dll (+ GuacTrainer.ini) next to Game64.exe. No game file is modified, and no file of the
# Vietnamese language pack (misc.dat, Game64.exe) is touched.
# Usage: install.ps1 [-GameDir "D:\Games\Guacamelee2"] [-AllowUnknownExe]
param([string]$GameDir = "", [switch]$AllowUnknownExe)
$ErrorActionPreference = "Stop"
$ExeName = "Game64.exe"
# Game64.exe builds this trainer was tested on: Epic vanilla (2023-07-07) and the same exe patched by the Vietnamese pack.
$KnownExe = @{
  "06E0E9646B3B5F67A855EFBAE9CD1A6DA708176E4FD5EF634E7AB711258B1976" = "vanilla Epic build"
  "96BC0E618D80342DE1B84C17D01B52DAA26594DC6359869B21B45EB5224174A3" = "Vietnamese-pack patched exe"
}

function Test-GameDir([string]$p) {
  return ($p -and (Test-Path (Join-Path $p $ExeName)) -and (Test-Path (Join-Path $p "fmodstudio64.dll")) -and
          ((Test-Path (Join-Path $p "resources.dat")) -or (Test-Path (Join-Path $p "levels.dat"))))
}
function Find-Game {
  $mdir = "$env:ProgramData\Epic\EpicGamesLauncher\Data\Manifests"
  if (Test-Path $mdir) {
    foreach ($f in Get-ChildItem $mdir -Filter *.item -ErrorAction SilentlyContinue) {
      try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json } catch { continue }
      if ($j.DisplayName -match 'Guacamelee' -and (Test-GameDir $j.InstallLocation)) { return $j.InstallLocation }
    }
  }
  $names = @("Guacamelee2","Guacamelee! 2","Guacamelee 2")
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($base in @("EpicGames","Epic Games","Program Files\Epic Games","Games")) {
      foreach ($n in $names) { $p = Join-Path $d.Root "$base\$n"; if (Test-GameDir $p) { return $p } }
    }
  }
  return ""
}

if (-not $GameDir) { $GameDir = Find-Game }
if (-not $GameDir) { $GameDir = Read-Host "Game folder not found automatically. Paste the folder that contains '$ExeName'" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$ExeName' (with fmodstudio64.dll / resources.dat) not found in '$GameDir'." }
if (Get-Process -Name "Game64" -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$GameDir*" }) { throw "Close the game first, then run the installer again." }

# ---- hash gate: the exe must be a build the trainer was tested on ---------------------------------------------
$exePath = Join-Path $GameDir $ExeName
$exeHash = (Get-FileHash $exePath -Algorithm SHA256).Hash.ToUpper()
if ($KnownExe.ContainsKey($exeHash)) {
  Write-Host "Game64.exe: $($KnownExe[$exeHash]) (sha256 $($exeHash.Substring(0,12))...) - OK"
} elseif ($AllowUnknownExe) {
  Write-Warning "Game64.exe is not a tested build (sha256 $exeHash). Continuing because of -AllowUnknownExe: the trainer finds everything by byte signatures at start-up and greys out any feature it cannot find (see GuacTrainer.log)."
} else {
  throw "Game64.exe sha256 $exeHash is not a tested build. Re-run with -AllowUnknownExe to install anyway."
}
$bytes = [IO.File]::ReadAllBytes($exePath)[0..0x3FF]
$pe = [BitConverter]::ToInt32($bytes, 0x3C)
if ([BitConverter]::ToUInt16($bytes, $pe + 4) -ne 0x8664) { throw "Game64.exe is not a 64-bit executable." }

# ---- payload check ------------------------------------------------------------------------------------------------
$payload  = Join-Path $PSScriptRoot "payload"
$sums = @{}
foreach ($l in Get-Content (Join-Path $PSScriptRoot "SHA256SUMS.txt")) { if ($l -match '^([0-9A-Fa-f]{64})\s+\*?(.+)$') { $sums[$Matches[2].Trim()] = $Matches[1].ToUpper() } }
foreach ($n in @("dinput8.dll","GuacTrainer.ini")) {
  $h = (Get-FileHash (Join-Path $payload $n) -Algorithm SHA256).Hash.ToUpper()
  if ($sums.ContainsKey("payload/$n") -and $sums["payload/$n"] -ne $h) { throw "payload\$n does not match SHA256SUMS.txt - the package is damaged." }
}

$dll      = Join-Path $GameDir "dinput8.dll"
$manifest = Join-Path $GameDir "GuacTrainer_install_manifest.txt"
if ((Test-Path $dll) -and -not (Test-Path $manifest)) {
  Copy-Item $dll "$dll.orig" -Force
  Write-Warning "An existing dinput8.dll was found and copied to dinput8.dll.orig (restored by Uninstall.bat). The trainer forwards to the Windows dinput8, not to that file."
}
Copy-Item (Join-Path $payload "dinput8.dll") $dll -Force
if ((Get-FileHash $dll -Algorithm SHA256).Hash -ne (Get-FileHash (Join-Path $payload "dinput8.dll") -Algorithm SHA256).Hash) { throw "Copy of dinput8.dll failed the hash check." }
$ini = Join-Path $GameDir "GuacTrainer.ini"
if (-not (Test-Path $ini)) { Copy-Item (Join-Path $payload "GuacTrainer.ini") $ini -Force } else { Write-Host "Keeping your existing GuacTrainer.ini" }
@("dinput8.dll","GuacTrainer.ini","GuacTrainer.log","dinput8.dll.orig") | Set-Content $manifest
Write-Host "Installed trainer into $GameDir"
Write-Host ""
Write-Host "Start the game normally. All features start OFF. Hotkeys (the game window must be focused):"
Write-Host "  F1 God Mode        F2 Infinite Stamina   F3 +10,000 Gold       F4 Unlimited Money"
Write-Host "  F5 Unlimited Jump  F6 Move Speed x2      F7 Show whole map     F8 One-Hit Kill"
Write-Host "  F9 Cycle speed x2/x3/x4   F10 Infinite Intenso   F11 +1,000 Platinum   F12 / Insert menu"
Write-Host ""
Write-Host "Offline play only: cheats can unlock achievements and post leaderboard scores."
Write-Host "Note: the keys and the menu were NOT tried in the game (it needs an Epic login). GuacTrainer.log shows what the trainer found."
