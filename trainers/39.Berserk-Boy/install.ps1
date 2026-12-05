# Berserk Boy trainer v1 - installer (PowerShell 5.1+). Offline / single-player use only. ASCII only.
# Usage:  powershell -ExecutionPolicy Bypass -File install.ps1 [-GameDir "D:\GOG Games\Berserk Boy"] [-NoPause]
# The game's own files are never edited: only winmm.dll is added to the game folder (next to BERSERK BOY.exe).
# The Berserk Boy Vietnamese pack (data.win, loc_all.csv, tg_text_*.yytex) is independent and is not touched.
param([string]$GameDir = "", [switch]$NoPause)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$dll  = Join-Path $here 'winmm.dll'
if (-not (Test-Path $dll)) { throw "winmm.dll not found next to install.ps1" }

# the one exe build this trainer is made for: BERSERK BOY.exe 0.0.6.3 (GOG build, GameMaker YYC, x64)
$knownHash = '970FDEFD98F9C826530BDA9C9115EF34B80F2756B27AA847C02B672946CE19EC'

function Test-GameDir([string]$d) { return ($d -and (Test-Path -LiteralPath (Join-Path $d 'BERSERK BOY.exe')) -and (Test-Path -LiteralPath (Join-Path $d 'data.win'))) }

# 1. find the game folder: -GameDir, then the GOG registry entry, then the usual folders on every fixed drive
if (-not $GameDir) {
  foreach ($k in 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1372090895', 'HKLM:\SOFTWARE\GOG.com\Games\1372090895') {
    if (Test-Path $k) { $p = (Get-ItemProperty $k -ErrorAction SilentlyContinue).path; if (Test-GameDir $p) { $GameDir = $p; break } }
  }
}
if (-not $GameDir) {
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    $bases = @($d.Root, (Join-Path $d.Root 'GOGGalaxy'), (Join-Path $d.Root 'GOG Games'), (Join-Path $d.Root 'Games'),
               (Join-Path $d.Root 'Program Files (x86)\GOG Galaxy\Games'), (Join-Path $d.Root 'Program Files\GOG Galaxy\Games'))
    foreach ($b in $bases) {
      if (-not (Test-Path $b)) { continue }
      foreach ($c in (Get-ChildItem $b -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -match 'Berserk' })) {
        if (Test-GameDir $c.FullName) { $GameDir = $c.FullName; break }
      }
      if ($GameDir) { break }
    }
    if ($GameDir) { break }
  }
}
if (-not $GameDir) { $GameDir = Read-Host "Path of the Berserk Boy folder (the one that contains BERSERK BOY.exe)" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$GameDir' is not the Berserk Boy folder (BERSERK BOY.exe and data.win not found)." }
Write-Host "Game folder: $GameDir"
$exe = Join-Path $GameDir 'BERSERK BOY.exe'

# 2. the game must be closed
if (Get-Process -Name 'BERSERK BOY' -ErrorAction SilentlyContinue) { throw "Close Berserk Boy first (check Task Manager - it can linger after closing)." }

# 3. exact build check: a different exe is refused, nothing is written (data.win may be vanilla or Vietnamese-patched: not checked)
$h = (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash
if ($h -ne $knownHash) {
  throw "This BERSERK BOY.exe is not the supported build (sha256 $h, expected $knownHash). Nothing was changed. Update / verify the game in GOG Galaxy to get version 0.0.6.3, or ask for a trainer for your build."
}
Write-Host "Detected: Berserk Boy 0.0.6.3 (GOG build)"

# 4. back up a foreign winmm.dll if there is one, install, verify by hash
$target = Join-Path $GameDir 'winmm.dll'
$ours   = (Get-FileHash $dll -Algorithm SHA256).Hash
$rec    = Join-Path $GameDir 'bb_install.json'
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
Write-Host "Installed. Start Berserk Boy (GOG Galaxy or the exe), load a save and press F10 for the trainer menu."
Write-Host "Log: $GameDir\bb_trainer.log"
Write-Host "Undo: run Uninstall.bat."
