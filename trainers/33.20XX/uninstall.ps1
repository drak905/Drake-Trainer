# 20XX trainer v1 - uninstaller. Restores the game folder to what it was before install.ps1.
param([string]$GameDir = "", [switch]$NoPause)
$ErrorActionPreference = 'Stop'
function Test-GameDir([string]$d) { return ($d -and (Test-Path -LiteralPath (Join-Path $d '20XX.exe')) -and (Test-Path -LiteralPath (Join-Path $d 'data'))) }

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
        if ((Test-GameDir $c.FullName) -and (Test-Path -LiteralPath (Join-Path $c.FullName 't20_install.json'))) { $GameDir = $c.FullName; break }
      }
      if ($GameDir) { break }
    }
    if ($GameDir) { break }
  }
}
if (-not $GameDir) { $GameDir = Read-Host "Path of the 20XX folder (the one that contains 20XX.exe)" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$GameDir' is not the 20XX folder." }
if (Get-Process -Name '20XX' -ErrorAction SilentlyContinue) { throw "Close 20XX first." }

$target = Join-Path $GameDir 'dinput8.dll'
$rec    = Join-Path $GameDir 't20_install.json'
$bak    = Join-Path $GameDir 'dinput8.dll.pre-trainer.bak'
$info   = $null
if (Test-Path -LiteralPath $rec) { $info = Get-Content -LiteralPath $rec -Raw | ConvertFrom-Json }

if (Test-Path -LiteralPath $target) {
  $cur = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
  $mine = $null
  if ($info) { $mine = $info.trainer_sha256 }
  elseif (Test-Path -LiteralPath (Join-Path $PSScriptRoot 'dinput8.dll')) { $mine = (Get-FileHash -LiteralPath (Join-Path $PSScriptRoot 'dinput8.dll') -Algorithm SHA256).Hash }
  if (-not $mine -or $cur -ne $mine) {
    Write-Warning "dinput8.dll in the game folder is not the trainer installed by this package (hash differs or unknown). Leaving it alone."
  } else {
    Remove-Item -LiteralPath $target -Force
    Write-Host "Removed dinput8.dll"
  }
}
if (Test-Path -LiteralPath $bak) {
  if (-not (Test-Path -LiteralPath $target)) {
    if ($info -and $info.backup_sha256 -and (Get-FileHash -LiteralPath $bak -Algorithm SHA256).Hash -ne $info.backup_sha256) { throw "Backup file does not match its recorded hash - not restoring." }
    Move-Item -LiteralPath $bak -Destination $target
    Write-Host "Restored the previous dinput8.dll"
  }
}
foreach ($n in 't20_trainer.log', 't20_trainer.ini', 't20_install.json', 't20_cmd.txt') {
  $p = Join-Path $GameDir $n
  if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force }
}
$left = Get-ChildItem -LiteralPath $GameDir -Filter 't20_*' -ErrorAction SilentlyContinue
if ($left) { Write-Warning ("left over: " + ($left.Name -join ', ')) }
if ($info -and $info.exe_sha256) {
  $h = (Get-FileHash -LiteralPath (Join-Path $GameDir '20XX.exe') -Algorithm SHA256).Hash
  if ($h -ne $info.exe_sha256) { Write-Warning "20XX.exe hash differs from the one seen at install time (the game was updated or repaired in between)." }
}
Write-Host "Uninstalled. The game folder is back to the state it had before the trainer was installed."
