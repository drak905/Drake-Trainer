# Midnight Fight Express - Trainer v1.0 installer (version.dll proxy). Safe to re-run.
# Usage: install.ps1 [-GameDir "E:\GOGGalaxy\Midnight Fight Express"]
# Touches only: version.dll (+ version.dll.orig if another mod already used that name) and
# MidnightFightExpress_Trainer_install_manifest.txt. The trainer later writes its own files into the
# MFETrainer\ folder. Never touches winmm.dll / MFEVietnamese\, so this pack and the Vietnamese pack
# install and uninstall in any order.
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "MidnightFightExpress.exe"
$DataDir = "MidnightFightExpress_Data"
$ManifestName = "MidnightFightExpress_Trainer_install_manifest.txt"
$Marker = "MFE-TRAINER-DLL-MARKER"
$RefHash = "680D78DD639BC7F57E90906501F2AB097DB3EE9B4A707A061CC8FD0AA8B0E9C2"   # GameAssembly.dll of the tested GOG build (Unity 2020.3.32f1)

function Test-GameDir([string]$p) {
  return ($p -and (Test-Path -LiteralPath (Join-Path $p $ExeName)) -and (Test-Path -LiteralPath (Join-Path $p "GameAssembly.dll")) -and (Test-Path -LiteralPath (Join-Path $p $DataDir)))
}
function Find-InFolder([string]$root, [int]$depth) {
  if (-not (Test-Path -LiteralPath $root)) { return "" }
  if (Test-GameDir $root) { return $root }
  if ($depth -le 0) { return "" }
  foreach ($d in (Get-ChildItem -LiteralPath $root -Directory -ErrorAction SilentlyContinue)) {
    $r = Find-InFolder $d.FullName ($depth - 1); if ($r) { return $r }
  }
  return ""
}
function Find-Game {
  # 1. GOG registry (game id 2024445598)
  foreach ($k in @("HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\2024445598","HKLM:\SOFTWARE\GOG.com\Games\2024445598")) {
    try { $v = Get-ItemProperty $k -ErrorAction Stop; foreach ($n in "path","PATH") { if ($v.$n -and (Test-GameDir $v.$n)) { return $v.$n } } } catch {}
  }
  # 2. common folders on every drive
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("GOGGalaxy","GOG Games","GOG Galaxy\Games","Program Files (x86)\GOG Galaxy\Games","Games")) {
      $r = Find-InFolder (Join-Path $d.Root $rel) 1; if ($r) { return $r }
    }
  }
  return ""
}
function Test-OurDll([string]$p) {
  # our own trainer dll carries a marker string; a foreign version.dll does not
  if (-not (Test-Path -LiteralPath $p)) { return $false }
  $b = [IO.File]::ReadAllBytes($p)
  return ([Text.Encoding]::ASCII.GetString($b).Contains($Marker))
}

if (-not $GameDir) { $GameDir = Find-Game }
if (-not $GameDir) { $GameDir = Read-Host "Game folder not found automatically. Paste the folder that contains '$ExeName'" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$ExeName' / 'GameAssembly.dll' / '$DataDir' not found in '$GameDir'. This pack is for the Windows build of Midnight Fight Express." }
if (Get-Process -Name "MidnightFightExpress" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($GameDir, [StringComparison]::OrdinalIgnoreCase) }) { throw "Close the game first, then run the installer again." }

$h = (Get-FileHash -LiteralPath (Join-Path $GameDir "GameAssembly.dll") -Algorithm SHA256).Hash
if ($h -ne $RefHash) {
  Write-Warning "GameAssembly.dll differs from the tested build. The trainer finds every function by name and disables what it cannot find,"
  Write-Warning "so it should not crash the game, but some features may not work. Details end up in MFETrainer\mfe_trainer.log."
}

$ours = Join-Path $PSScriptRoot "payload\version.dll"
if (-not (Test-Path -LiteralPath $ours)) { throw "payload\version.dll is missing - unzip the whole pack first." }
$oursHash = (Get-FileHash -LiteralPath $ours -Algorithm SHA256).Hash
$sums = Join-Path $PSScriptRoot "SHA256SUMS.txt"
if (Test-Path -LiteralPath $sums) {
  $line = Get-Content -LiteralPath $sums | Where-Object { $_ -match 'payload[\\/]version\.dll\s*$' } | Select-Object -First 1
  if ($line -and ($line.Split(' ')[0].ToUpper() -ne $oursHash)) { throw "payload\version.dll does not match SHA256SUMS.txt - the download is damaged." }
}

$dst = Join-Path $GameDir "version.dll"
if ((Test-Path -LiteralPath $dst) -and ((Get-FileHash -LiteralPath $dst -Algorithm SHA256).Hash -ne $oursHash) -and -not (Test-OurDll $dst)) {
  # a foreign version.dll (another mod): keep it so Uninstall can put it back
  $bak = "$dst.orig"
  if (-not (Test-Path -LiteralPath $bak)) { Copy-Item -LiteralPath $dst $bak -Force; Write-Host "Existing version.dll backed up as version.dll.orig" }
  else { Write-Warning "version.dll.orig already exists - leaving it as is." }
}
Copy-Item -LiteralPath $ours $dst -Force
if ((Get-FileHash -LiteralPath $dst -Algorithm SHA256).Hash -ne $oursHash) { throw "Install verification failed (version.dll hash mismatch)." }
"version.dll" | Set-Content -LiteralPath (Join-Path $GameDir $ManifestName) -Encoding ASCII

Write-Host ""
Write-Host "Installed the Midnight Fight Express trainer into $GameDir (version.dll, hash verified)."
Write-Host "Start the game (GOG Galaxy can stay open), load a save and press F9 (or Insert) to open the trainer menu."
Write-Host "IMPORTANT: back up your save first (see README). Cheats can affect GOG Galaxy achievements and leaderboards."
