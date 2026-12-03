# Wonder Boy: The Dragon's Trap trainer v1 - uninstaller. Restores the game folder to what it was before install.ps1.
param([string]$GameDir = "", [switch]$NoPause)
$ErrorActionPreference = 'Stop'
function Test-GameDir([string]$d) { return ($d -and (Test-Path (Join-Path $d 'exe64\wb.exe')) -and (Test-Path (Join-Path $d 'bin_pc'))) }

if (-not $GameDir) {
  $m = 'C:\ProgramData\Epic\EpicGamesLauncher\Data\Manifests'
  if (Test-Path $m) {
    foreach ($f in Get-ChildItem $m -Filter *.item -ErrorAction SilentlyContinue) {
      try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json } catch { continue }
      if (($j.InstallLocation -like '*WonderBoyTheDragonsT*' -or $j.LaunchExecutable -like '*wonderboy*') -and (Test-GameDir $j.InstallLocation) -and (Test-Path (Join-Path $j.InstallLocation 'exe64\wbdt_install.json'))) { $GameDir = $j.InstallLocation; break }
    }
  }
}
if (-not $GameDir) {
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    $bases = @($d.Root, (Join-Path $d.Root 'EpicGames'), (Join-Path $d.Root 'Epic Games'), (Join-Path $d.Root 'Games'),
               (Join-Path $d.Root 'Program Files\Epic Games'), (Join-Path $d.Root 'Program Files (x86)\Epic Games'))
    foreach ($b in $bases) {
      if (-not (Test-Path $b)) { continue }
      foreach ($c in (Get-ChildItem $b -Directory -Filter 'WonderBoyTheDragonsT*' -ErrorAction SilentlyContinue)) {
        if (Test-GameDir $c.FullName) { $GameDir = $c.FullName; break }
      }
      if ($GameDir) { break }
    }
    if ($GameDir) { break }
  }
}
if (-not $GameDir) { $GameDir = Read-Host "Path of the Wonder Boy: The Dragon's Trap folder" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$GameDir' is not the game folder." }
$exeDir = Join-Path $GameDir 'exe64'
if (Get-Process -Name 'wb','wb_gl' -ErrorAction SilentlyContinue) { throw "Close Wonder Boy first." }

$target = Join-Path $exeDir 'winmm.dll'
$rec    = Join-Path $exeDir 'wbdt_install.json'
$bak    = Join-Path $exeDir 'winmm.dll.pre-trainer.bak'
$info   = $null
if (Test-Path $rec) { $info = Get-Content $rec -Raw | ConvertFrom-Json }

if (Test-Path $target) {
  $cur = (Get-FileHash $target -Algorithm SHA256).Hash
  if ($info -and $cur -ne $info.trainer_sha256) {
    Write-Warning "exe64\winmm.dll is not the trainer installed by this package (hash differs). Leaving it alone."
  } else {
    Remove-Item $target -Force
    Write-Host "Removed exe64\winmm.dll"
  }
}
if (Test-Path $bak) {
  if (-not (Test-Path $target)) {
    if ($info -and $info.backup_sha256 -and (Get-FileHash $bak -Algorithm SHA256).Hash -ne $info.backup_sha256) { throw "Backup file does not match its recorded hash - not restoring." }
    Move-Item $bak $target
    Write-Host "Restored the previous exe64\winmm.dll"
  }
}
# trainer's own files
foreach ($n in 'wbdt_trainer.log','wbdt_trainer.ini','wbdt_trainer_ui.ini','wbdt_install.json','wbdt_cmd.txt','wbdt_debug.flag','wbdt_menu_open.flag','wbdt_ram.bin') {
  $p = Join-Path $exeDir $n
  if (Test-Path $p) { Remove-Item $p -Force }
}
# verify: the game's exe is untouched and no trainer file is left
$left = Get-ChildItem $exeDir -Filter 'wbdt_*' -ErrorAction SilentlyContinue
if ($left) { Write-Warning ("left over: " + ($left.Name -join ', ')) }
if ($info -and $info.wb_exe_sha256) {
  $h = (Get-FileHash (Join-Path $exeDir 'wb.exe') -Algorithm SHA256).Hash
  if ($h -ne $info.wb_exe_sha256) { Write-Warning "wb.exe hash differs from the one seen at install time (the game was updated or repaired in between)." }
}
Write-Host "Uninstalled. The game folder is back to the state it had before the trainer was installed."
