# Berserk Boy trainer v1 - uninstaller. Restores the game folder to what it was before install.ps1. ASCII only.
# Removes only winmm.dll (if it is the trainer from this package) and the bb_* files. The Vietnamese pack is not touched.
param([string]$GameDir = "", [switch]$NoPause)
$ErrorActionPreference = 'Stop'
function Test-GameDir([string]$d) { return ($d -and (Test-Path -LiteralPath (Join-Path $d 'BERSERK BOY.exe')) -and (Test-Path -LiteralPath (Join-Path $d 'data.win'))) }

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
        if ((Test-GameDir $c.FullName) -and (Test-Path -LiteralPath (Join-Path $c.FullName 'bb_install.json'))) { $GameDir = $c.FullName; break }
      }
      if ($GameDir) { break }
    }
    if ($GameDir) { break }
  }
}
if (-not $GameDir) { $GameDir = Read-Host "Path of the Berserk Boy folder (the one that contains BERSERK BOY.exe)" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$GameDir' is not the Berserk Boy folder." }
if (Get-Process -Name 'BERSERK BOY' -ErrorAction SilentlyContinue) { throw "Close Berserk Boy first." }

$target = Join-Path $GameDir 'winmm.dll'
$rec    = Join-Path $GameDir 'bb_install.json'
$bak    = Join-Path $GameDir 'winmm.dll.pre-trainer.bak'
$info   = $null
if (Test-Path -LiteralPath $rec) { $info = Get-Content -LiteralPath $rec -Raw | ConvertFrom-Json }

if (Test-Path -LiteralPath $target) {
  $cur = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
  $mine = $null
  if ($info) { $mine = $info.trainer_sha256 }
  elseif (Test-Path -LiteralPath (Join-Path $PSScriptRoot 'winmm.dll')) { $mine = (Get-FileHash -LiteralPath (Join-Path $PSScriptRoot 'winmm.dll') -Algorithm SHA256).Hash }
  if (-not $mine -or $cur -ne $mine) {
    Write-Warning "winmm.dll in the game folder is not the trainer installed by this package (hash differs or unknown). Leaving it alone."
  } else {
    Remove-Item -LiteralPath $target -Force
    Write-Host "Removed winmm.dll"
  }
}
if (Test-Path -LiteralPath $bak) {
  if (-not (Test-Path -LiteralPath $target)) {
    if ($info -and $info.backup_sha256 -and (Get-FileHash -LiteralPath $bak -Algorithm SHA256).Hash -ne $info.backup_sha256) { throw "Backup file does not match its recorded hash - not restoring." }
    Move-Item -LiteralPath $bak -Destination $target
    Write-Host "Restored the previous winmm.dll"
  }
}
foreach ($n in 'bb_trainer.log', 'bb_trainer.ini', 'bb_trainer_ui.ini', 'bb_install.json', 'bb_cmd.txt', 'bb_menu_open.flag') {
  $p = Join-Path $GameDir $n
  if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force }
}
$left = Get-ChildItem -LiteralPath $GameDir -Filter 'bb_*' -ErrorAction SilentlyContinue
if ($left) { Write-Warning ("left over: " + ($left.Name -join ', ')) }
if ($info -and $info.exe_sha256) {
  $h = (Get-FileHash -LiteralPath (Join-Path $GameDir 'BERSERK BOY.exe') -Algorithm SHA256).Hash
  if ($h -ne $info.exe_sha256) { Write-Warning "BERSERK BOY.exe hash differs from the one seen at install time (the game was updated or repaired in between)." }
}
Write-Host "Uninstalled. The game folder is back to the state it had before the trainer was installed."
