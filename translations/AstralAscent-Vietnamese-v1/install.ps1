# Astral Ascent Vietnamese language pack - installer (PowerShell 5.1+).  Offline / single-player use.
# It replaces dictionary_localisation_english.json with the Vietnamese text and keeps the original as dictionary_localisation_english.json.VANILLA.
# Usage:  powershell -ExecutionPolicy Bypass -File install.ps1 [-GameDir "F:\EpicGames\AstralAscentuVPSi"] [-Force]
param([string]$GameDir = "", [switch]$Force)
$ErrorActionPreference = 'Stop'
$here    = Split-Path -Parent $MyInvocation.MyCommand.Path
$payload = Join-Path $here 'payload\dictionary_localisation_english.json'
if (-not (Test-Path $payload)) { throw "payload\dictionary_localisation_english.json not found next to install.ps1" }
$name = 'dictionary_localisation_english.json'

# the English file of Astral Ascent 2.7.6 (the version this pack was built from)
$vanillaHash = '9BF6E06D825E97D8D3041F78AAE658316DCE6DDBB22BE9B04E0AE56F03D9A7FC'
$knownExe = @{ '714E5E36811330373CA083075CC80ED392949A6941DB4A75F02F13FA0078787A' = 'Astral Ascent 2.7.6' }

# 1. find the game folder: Epic manifest, then EpicGames\AstralAscentuVPSi on every drive
if (-not $GameDir) {
  $m = 'C:\ProgramData\Epic\EpicGamesLauncher\Data\Manifests'
  if (Test-Path $m) {
    foreach ($f in Get-ChildItem $m -Filter *.item -ErrorAction SilentlyContinue) {
      try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json } catch { continue }
      if ($j.LaunchExecutable -eq 'Astral Ascent.exe' -and (Test-Path $j.InstallLocation)) { $GameDir = $j.InstallLocation; break }
    }
  }
}
if (-not $GameDir) {
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @('EpicGames\AstralAscentuVPSi','Epic Games\AstralAscentuVPSi','Program Files\Epic Games\AstralAscent','Epic Games\AstralAscent','EpicGames\AstralAscent')) {
      $c = Join-Path $d.Root $rel
      if (Test-Path (Join-Path $c 'Astral Ascent.exe')) { $GameDir = $c; break }
    }
    if ($GameDir) { break }
  }
}
if (-not $GameDir) { $GameDir = Read-Host "Path of the Astral Ascent folder (the one containing 'Astral Ascent.exe')" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
$exe = Join-Path $GameDir 'Astral Ascent.exe'
if (-not (Test-Path $exe)) { throw "'Astral Ascent.exe' not found in '$GameDir'." }
Write-Host "Game folder: $GameDir"

# 2. the game must be closed
if (Get-Process -Name 'Astral Ascent' -ErrorAction SilentlyContinue) { throw "Close Astral Ascent first (check Task Manager - it can linger after closing)." }

# 3. version note
$eh = (Get-FileHash $exe -Algorithm SHA256).Hash
if ($knownExe.ContainsKey($eh)) { Write-Host "Detected: $($knownExe[$eh])" } else { Write-Warning "Unknown Astral Ascent.exe (sha256 $eh). The pack was built from 2.7.6; new texts of a newer version will be missing or shown wrongly." }

# 4. install
$target = Join-Path $GameDir $name
$bak    = Join-Path $GameDir ($name + '.VANILLA')
if (-not (Test-Path $target)) { throw "$name not found in the game folder. Use Epic 'Verify' to restore it, then run this installer again." }
$ours = (Get-FileHash $payload -Algorithm SHA256).Hash
$cur  = (Get-FileHash $target -Algorithm SHA256).Hash
if ($cur -eq $ours) { Write-Host "Vietnamese pack already installed (identical file)."; exit 0 }
if ($cur -eq $vanillaHash) {
  Copy-Item $target $bak -Force
  Write-Host "Original English file saved as $name.VANILLA"
} else {
  Write-Warning "$name is not the original 2.7.6 file (sha256 $cur): the game was updated or the file was edited."
  if (-not $Force) { $a = Read-Host "Install anyway? (y/N)"; if ($a -notmatch '^[yY]') { Write-Host "Aborted."; exit 1 } }
  if (-not (Test-Path $bak)) { Copy-Item $target $bak; Write-Host "Current file saved as $name.VANILLA" }
}
Copy-Item $payload $target -Force
if ((Get-FileHash $target -Algorithm SHA256).Hash -ne $ours) { throw "Copy verification failed." }
Write-Host ""
Write-Host "Installed. Start the game and set the language to English (Options > Gameplay > Text Language): the English slot now shows Vietnamese."
Write-Host "Your save files and the trainer (winmm.dll, F10) are not touched. After an Epic update or 'Verify', run Install.bat again."
