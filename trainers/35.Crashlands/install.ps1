# Crashlands trainer v1 - installer (PowerShell 5.1+). Offline / single-player use only. ASCII only.
# Usage:  powershell -ExecutionPolicy Bypass -File install.ps1 [-GameDir "D:\Games\Crashlands"] [-NoPause]
# The game's own files are never edited: only winmm.dll is added to the game folder (next to Crashlands.exe).
# The Crashlands Vietnamese pack (json files) is independent and is not touched.
param([string]$GameDir = "", [switch]$NoPause)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$dll  = Join-Path $here 'winmm.dll'
if (-not (Test-Path $dll)) { throw "winmm.dll not found next to install.ps1" }

# the one Crashlands.exe build this trainer is made for: Crashlands v100.0.164.0 (Epic Games build, GameMaker YYC)
$knownHash = '4E7D7A1ADB62100DC2A5638CB86DF3C3FB61F1E7FF0CD5E8D0583EEE8EFB4E0B'

function Test-GameDir([string]$d) { return ($d -and (Test-Path -LiteralPath (Join-Path $d 'Crashlands.exe')) -and (Test-Path -LiteralPath (Join-Path $d 'data.win'))) }

# 1. find the game folder: -GameDir, then Epic launcher manifests, then the usual folders on every fixed drive
if (-not $GameDir) {
  $m = Join-Path $env:ProgramData 'Epic\EpicGamesLauncher\Data\Manifests'
  if (Test-Path $m) {
    foreach ($f in Get-ChildItem $m -Filter *.item -ErrorAction SilentlyContinue) {
      try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json } catch { continue }
      if (($j.LaunchExecutable -eq 'Crashlands.exe') -and (Test-GameDir $j.InstallLocation)) { $GameDir = $j.InstallLocation; break }
    }
  }
}
if (-not $GameDir) {
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    $bases = @($d.Root, (Join-Path $d.Root 'EpicGames'), (Join-Path $d.Root 'Epic Games'), (Join-Path $d.Root 'Games'),
               (Join-Path $d.Root 'Program Files\Epic Games'), (Join-Path $d.Root 'Program Files (x86)\Epic Games'))
    foreach ($b in $bases) {
      if (-not (Test-Path $b)) { continue }
      foreach ($c in (Get-ChildItem $b -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -match 'Crashlands' })) {
        if (Test-GameDir $c.FullName) { $GameDir = $c.FullName; break }
      }
      if ($GameDir) { break }
    }
    if ($GameDir) { break }
  }
}
if (-not $GameDir) { $GameDir = Read-Host "Path of the Crashlands folder (the one that contains Crashlands.exe)" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$GameDir' is not the Crashlands folder (Crashlands.exe and data.win not found)." }
Write-Host "Game folder: $GameDir"
$exe = Join-Path $GameDir 'Crashlands.exe'

# 2. the game must be closed
if (Get-Process -Name 'Crashlands' -ErrorAction SilentlyContinue) { throw "Close Crashlands first (check Task Manager - it can linger after closing)." }

# 3. exact build check: a different Crashlands.exe is refused, nothing is written
$h = (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash
if ($h -ne $knownHash) {
  throw "This Crashlands.exe is not the supported build (sha256 $h, expected $knownHash). Nothing was changed. Use Epic's Verify/Update to get v100.0.164.0, or ask for a trainer for your build."
}
Write-Host "Detected: Crashlands v100.0.164.0 (Epic build)"

# 4. back up a foreign winmm.dll if there is one, install, verify by hash
$target = Join-Path $GameDir 'winmm.dll'
$ours   = (Get-FileHash $dll -Algorithm SHA256).Hash
$rec    = Join-Path $GameDir 'cl_install.json'
$bak    = Join-Path $GameDir 'winmm.dll.pre-trainer.bak'
$info   = [ordered]@{ version = '1.0'; installed = (Get-Date).ToString('o'); trainer_sha256 = $ours; backup = $null; backup_sha256 = $null; exe_sha256 = $h }
if (Test-Path -LiteralPath $target) {
  $cur = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
  if ($cur -eq $ours) { Write-Host "Trainer already installed (identical winmm.dll)."; exit 0 }
  if (-not (Test-Path -LiteralPath $bak)) { Copy-Item -LiteralPath $target -Destination $bak; Write-Host "Existing winmm.dll saved as winmm.dll.pre-trainer.bak" }
  $info.backup = 'winmm.dll.pre-trainer.bak'; $info.backup_sha256 = (Get-FileHash -LiteralPath $bak -Algorithm SHA256).Hash
  if ($info.backup_sha256 -ne $cur) { throw "Backup verification failed." }
}
Copy-Item -LiteralPath $dll -Destination $target -Force
if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $ours) { throw "Copy verification failed." }
$info | ConvertTo-Json | Set-Content -LiteralPath $rec -Encoding UTF8
Write-Host ""
Write-Host "Installed. Start Crashlands FROM THE EPIC GAMES LAUNCHER, load a save and press F10 for the trainer menu."
Write-Host "Log: $GameDir\cl_trainer.log"
Write-Host "Undo: run Uninstall.bat."
