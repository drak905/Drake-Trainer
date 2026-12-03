# Wonder Boy: The Dragon's Trap trainer v1 - installer (PowerShell 5.1+).  Single-player / offline use only.
# Usage:  powershell -ExecutionPolicy Bypass -File install.ps1 [-GameDir "D:\Games\WonderBoyTheDragonsT..."] [-Force] [-NoPause]
param([string]$GameDir = "", [switch]$Force, [switch]$NoPause)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$dll  = Join-Path $here 'winmm.dll'
if (-not (Test-Path $dll)) { throw "winmm.dll not found next to install.ps1" }

# the one exe build this trainer was written for: Wonder Boy: The Dragon's Trap 1.03g (Epic), wb.exe 3,586,560 bytes
$known = @{
  '6A23CD37D27457AACB61217DDE3E5CC6CDDB8CEDF616EAA2DBA93FAA8FB59F94' = "Wonder Boy: The Dragon's Trap 1.03g (build Feb 16 2022)"
}

function Test-GameDir([string]$d) {
  return ($d -and (Test-Path (Join-Path $d 'exe64\wb.exe')) -and (Test-Path (Join-Path $d 'bin_pc')))
}

# 1. the proxy forwards to C:\Windows\System32\winmm.dll (the path is fixed inside the DLL)
if ($env:SystemRoot -ne 'C:\Windows') {
  throw "Windows is installed in '$env:SystemRoot'. This build forwards to C:\Windows\System32\winmm.dll and would not load. Rebuild from source\ (edit src\winmm.def)."
}

# 2. find the game folder: Epic launcher manifests first, then every fixed drive
if (-not $GameDir) {
  $m = 'C:\ProgramData\Epic\EpicGamesLauncher\Data\Manifests'
  if (Test-Path $m) {
    foreach ($f in Get-ChildItem $m -Filter *.item -ErrorAction SilentlyContinue) {
      try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json } catch { continue }
      if (($j.InstallLocation -like '*WonderBoyTheDragonsT*' -or $j.LaunchExecutable -like '*wonderboy*') -and (Test-GameDir $j.InstallLocation)) { $GameDir = $j.InstallLocation; break }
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
if (-not $GameDir) { $GameDir = Read-Host "Path of the Wonder Boy: The Dragon's Trap folder (the one containing exe64\wb.exe)" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$GameDir' is not the game folder (exe64\wb.exe and bin_pc\ not found)." }
Write-Host "Game folder: $GameDir"
$exeDir = Join-Path $GameDir 'exe64'
$exe    = Join-Path $exeDir 'wb.exe'
if (-not (Test-Path (Join-Path $GameDir '.egstore'))) { Write-Warning "No .egstore folder: this does not look like an Epic Games copy. Continuing." }

# 3. the game must be closed (winmm.dll is locked while it runs)
if (Get-Process -Name 'wb','wb_gl' -ErrorAction SilentlyContinue) { throw "Close Wonder Boy first (check Task Manager - it can linger after closing)." }

# 4. version check
$h = (Get-FileHash $exe -Algorithm SHA256).Hash
if ($known.ContainsKey($h)) { Write-Host "Detected: $($known[$h])" }
else {
  Write-Warning "Unknown wb.exe (sha256 $h). The trainer checks the game's build at start-up and simply disables itself (see wbdt_trainer.log) if it does not match, but it is only made for 1.03g."
  if (-not $Force) { $a = Read-Host "Install anyway? (y/N)"; if ($a -notmatch '^[yY]') { Write-Host "Aborted."; exit 1 } }
}

# 5. back up what is there, install, verify by hash
$target = Join-Path $exeDir 'winmm.dll'
$ours   = (Get-FileHash $dll -Algorithm SHA256).Hash
$rec    = Join-Path $exeDir 'wbdt_install.json'
$bak    = Join-Path $exeDir 'winmm.dll.pre-trainer.bak'
$info   = [ordered]@{ version = '1.0'; installed = (Get-Date).ToString('o'); trainer_sha256 = $ours; backup = $null; backup_sha256 = $null; wb_exe_sha256 = $h }
if (Test-Path $target) {
  $cur = (Get-FileHash $target -Algorithm SHA256).Hash
  if ($cur -eq $ours) { Write-Host "Trainer already installed (identical winmm.dll)."; if (-not $NoPause) { }; exit 0 }
  if (-not (Test-Path $bak)) { Copy-Item $target $bak; Write-Host "Existing winmm.dll saved as winmm.dll.pre-trainer.bak" }
  $info.backup = 'winmm.dll.pre-trainer.bak'; $info.backup_sha256 = (Get-FileHash $bak -Algorithm SHA256).Hash
  if ($info.backup_sha256 -ne $cur) { throw "Backup verification failed." }
}
Copy-Item $dll $target -Force
if ((Get-FileHash $target -Algorithm SHA256).Hash -ne $ours) { throw "Copy verification failed." }
$info | ConvertTo-Json | Set-Content $rec -Encoding UTF8
Write-Host ""
Write-Host "Installed.  Start the game from the Epic Games launcher, load or start a game and press F10 for the trainer menu."
Write-Host "Log file: $exeDir\wbdt_trainer.log   (after the first run it should contain 'Present hooked' and 'ImGui initialised')"
Write-Host "Undo: run Uninstall.bat."

