# Crashlands trainer v1 - uninstaller. Restores the game folder to what it was before install.ps1. ASCII only.
# Removes only winmm.dll (if it is the trainer from this package) and the cl_* files. The Vietnamese pack is not touched.
param([string]$GameDir = "", [switch]$NoPause)
$ErrorActionPreference = 'Stop'
function Test-GameDir([string]$d) { return ($d -and (Test-Path -LiteralPath (Join-Path $d 'Crashlands.exe')) -and (Test-Path -LiteralPath (Join-Path $d 'data.win'))) }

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
        if ((Test-GameDir $c.FullName) -and (Test-Path -LiteralPath (Join-Path $c.FullName 'cl_install.json'))) { $GameDir = $c.FullName; break }
      }
      if ($GameDir) { break }
    }
    if ($GameDir) { break }
  }
}
if (-not $GameDir) { $GameDir = Read-Host "Path of the Crashlands folder (the one that contains Crashlands.exe)" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$GameDir' is not the Crashlands folder." }
if (Get-Process -Name 'Crashlands' -ErrorAction SilentlyContinue) { throw "Close Crashlands first." }

$target = Join-Path $GameDir 'winmm.dll'
$rec    = Join-Path $GameDir 'cl_install.json'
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
foreach ($n in 'cl_trainer.log', 'cl_trainer.ini', 'cl_trainer_ui.ini', 'cl_install.json', 'cl_cmd.txt', 'cl_menu_open.flag') {
  $p = Join-Path $GameDir $n
  if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force }
}
$left = Get-ChildItem -LiteralPath $GameDir -Filter 'cl_*' -ErrorAction SilentlyContinue
if ($left) { Write-Warning ("left over: " + ($left.Name -join ', ')) }
if ($info -and $info.exe_sha256) {
  $h = (Get-FileHash -LiteralPath (Join-Path $GameDir 'Crashlands.exe') -Algorithm SHA256).Hash
  if ($h -ne $info.exe_sha256) { Write-Warning "Crashlands.exe hash differs from the one seen at install time (the game was updated or repaired in between)." }
}
Write-Host "Uninstalled. The game folder is back to the state it had before the trainer was installed."
