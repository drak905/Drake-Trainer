# 20XX trainer v1 - installer (PowerShell 5.1+). Offline / single-player use only.
# Usage:  powershell -ExecutionPolicy Bypass -File install.ps1 [-GameDir "D:\Games\20XX"] [-NoPause]
# The game's own files are never edited: only dinput8.dll is added to the game folder (next to 20XX.exe).
param([string]$GameDir = "", [switch]$NoPause)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$dll  = Join-Path $here 'dinput8.dll'
if (-not (Test-Path $dll)) { throw "dinput8.dll not found next to install.ps1" }

# the one 20XX.exe build this trainer is made for: 20XX 1.42.13 (Epic Games build "Quail")
$knownHash = '9778689DC6BB5821DA9373761068A26A2F94DBF01FEFE0D616C3DBE0C57D99D2'

function Test-GameDir([string]$d) { return ($d -and (Test-Path -LiteralPath (Join-Path $d '20XX.exe')) -and (Test-Path -LiteralPath (Join-Path $d 'data'))) }

# 1. find the game folder: -GameDir, then Epic launcher manifests, then the usual folders on every fixed drive
if (-not $GameDir) {
  $m = Join-Path $env:ProgramData 'Epic\EpicGamesLauncher\Data\Manifests'
  if (Test-Path $m) {
    foreach ($f in Get-ChildItem $m -Filter *.item -ErrorAction SilentlyContinue) {
      try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json } catch { continue }
      if (($j.AppName -eq 'Quail' -or $j.LaunchExecutable -eq '20XX.exe') -and (Test-GameDir $j.InstallLocation)) { $GameDir = $j.InstallLocation; break }
    }
  }
}
if (-not $GameDir) {
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    $bases = @($d.Root, (Join-Path $d.Root 'EpicGames'), (Join-Path $d.Root 'Epic Games'), (Join-Path $d.Root 'Games'),
               (Join-Path $d.Root 'Program Files\Epic Games'), (Join-Path $d.Root 'Program Files (x86)\Epic Games'))
    foreach ($b in $bases) {
      if (-not (Test-Path $b)) { continue }
      foreach ($c in (Get-ChildItem $b -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -match '20XX|TwentyXX' })) {
        if (Test-GameDir $c.FullName) { $GameDir = $c.FullName; break }
      }
      if ($GameDir) { break }
    }
    if ($GameDir) { break }
  }
}
if (-not $GameDir) { $GameDir = Read-Host "Path of the 20XX folder (the one that contains 20XX.exe)" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$GameDir' is not the 20XX folder (20XX.exe and data\ not found)." }
Write-Host "Game folder: $GameDir"
$exe = Join-Path $GameDir '20XX.exe'

# 2. the game must be closed
if (Get-Process -Name '20XX' -ErrorAction SilentlyContinue) { throw "Close 20XX first (check Task Manager - it can linger after closing)." }

# 3. exact build check: a different 20XX.exe is refused, nothing is written
$h = (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash
if ($h -ne $knownHash) {
  throw "This 20XX.exe is not the supported build (sha256 $h, expected $knownHash). Nothing was changed. Use Epic's Verify/Update to get build 1.42.13, or ask for a trainer for your build."
}
Write-Host "Detected: 20XX 1.42.13 (Epic build)"

# 4. back up a foreign dinput8.dll if there is one, install, verify by hash
$target = Join-Path $GameDir 'dinput8.dll'
$ours   = (Get-FileHash $dll -Algorithm SHA256).Hash
$rec    = Join-Path $GameDir 't20_install.json'
$bak    = Join-Path $GameDir 'dinput8.dll.pre-trainer.bak'
$info   = [ordered]@{ version = '1.0'; installed = (Get-Date).ToString('o'); trainer_sha256 = $ours; backup = $null; backup_sha256 = $null; exe_sha256 = $h }
if (Test-Path -LiteralPath $target) {
  $cur = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
  if ($cur -eq $ours) { Write-Host "Trainer already installed (identical dinput8.dll)."; exit 0 }
  if (-not (Test-Path -LiteralPath $bak)) { Copy-Item -LiteralPath $target -Destination $bak; Write-Host "Existing dinput8.dll saved as dinput8.dll.pre-trainer.bak" }
  $info.backup = 'dinput8.dll.pre-trainer.bak'; $info.backup_sha256 = (Get-FileHash -LiteralPath $bak -Algorithm SHA256).Hash
  if ($info.backup_sha256 -ne $cur) { throw "Backup verification failed." }
}
Copy-Item -LiteralPath $dll -Destination $target -Force
if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $ours) { throw "Copy verification failed." }
$info | ConvertTo-Json | Set-Content -LiteralPath $rec -Encoding UTF8
Write-Host ""
Write-Host "Installed. Start 20XX (from the Epic launcher or 20XX.exe), start a run and press F9 for the trainer menu."
Write-Host "Log: $GameDir\t20_trainer.log"
Write-Host "Undo: run Uninstall.bat."
