# Midnight Fight Express - Vietnamese language pack installer (winmm.dll proxy). Safe to re-run.
# Usage: install.ps1 [-GameDir "E:\GOGGalaxy\Midnight Fight Express"] [-Force]
# Touches only: winmm.dll (a foreign one is kept as winmm.dll.orig), MFEVietnamese\*, MidnightFightExpress_Vietnamese_install_manifest.txt.
# Never touches version.dll / MFETrainer\ (the trainer pack), so both packs install and uninstall in any order.
param([string]$GameDir = "", [switch]$Force)
$ErrorActionPreference = "Stop"
$ExeName = "MidnightFightExpress.exe"
$ManifestName = "MidnightFightExpress_Vietnamese_install_manifest.txt"
$RefHash = "680D78DD639BC7F57E90906501F2AB097DB3EE9B4A707A061CC8FD0AA8B0E9C2"   # GameAssembly.dll of the supported build (GOG 1.021, Unity 2020.3.32f1)

function Test-GameDir([string]$p) {
  return ($p -and (Test-Path -LiteralPath (Join-Path $p $ExeName)) -and (Test-Path -LiteralPath (Join-Path $p "GameAssembly.dll")) -and (Test-Path -LiteralPath (Join-Path $p "MidnightFightExpress_Data")))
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
  # 1) GOG registry (game id 2024445598)
  foreach ($k in @("HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\2024445598","HKLM:\SOFTWARE\GOG.com\Games\2024445598")) {
    try { $p = (Get-ItemProperty $k -ErrorAction Stop).path; if ($p -and (Test-GameDir $p)) { return $p } } catch {}
  }
  # 2) Steam libraries
  $steamRoots = @()
  foreach ($k in @("HKLM:\SOFTWARE\WOW6432Node\Valve\Steam","HKLM:\SOFTWARE\Valve\Steam","HKCU:\Software\Valve\Steam")) {
    try { $v = (Get-ItemProperty $k -ErrorAction Stop); foreach ($n in "InstallPath","SteamPath") { if ($v.$n) { $steamRoots += $v.$n } } } catch {}
  }
  foreach ($s in ($steamRoots | Select-Object -Unique)) {
    $vdf = Join-Path $s "steamapps\libraryfolders.vdf"
    $libs = @($s)
    if (Test-Path $vdf) { foreach ($m in [regex]::Matches((Get-Content $vdf -Raw), '"path"\s+"([^"]+)"')) { $libs += $m.Groups[1].Value.Replace('\\','\') } }
    foreach ($l in $libs) { $r = Find-InFolder (Join-Path $l "steamapps\common") 1; if ($r) { return $r } }
  }
  # 3) common folders on every fixed drive
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("GOGGalaxy","GOG Galaxy\Games","GOG Games","Program Files (x86)\GOG Galaxy\Games","Games","EpicGames","Epic Games","SteamLibrary\steamapps\common","Program Files (x86)\Steam\steamapps\common")) {
      $r = Find-InFolder (Join-Path $d.Root $rel) 1; if ($r) { return $r }
    }
  }
  return ""
}

if (-not $GameDir) { $GameDir = Find-Game }
if (-not $GameDir) { $GameDir = Read-Host "Game folder not found automatically. Paste (or drag in) the folder that contains '$ExeName'" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$ExeName' / 'GameAssembly.dll' / 'MidnightFightExpress_Data' not found in '$GameDir'. This pack is for the Windows build of Midnight Fight Express." }
if (Get-Process -Name "MidnightFightExpress" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($GameDir, [StringComparison]::OrdinalIgnoreCase) }) { throw "Close the game first, then run the installer again." }

$h = (Get-FileHash -LiteralPath (Join-Path $GameDir "GameAssembly.dll") -Algorithm SHA256).Hash
if ($h -ne $RefHash) {
  Write-Warning "GameAssembly.dll ($h) is not the supported build ($RefHash)."
  Write-Warning "The pack checks the code bytes it hooks and stays inert on another build, so Vietnamese would not appear."
  if (-not $Force) { throw "Stopped. Update/verify the game to GOG version 1.021, or run with -Force to install anyway." }
}

$dstWinmm = Join-Path $GameDir "winmm.dll"
$ours = Join-Path $PSScriptRoot "payload\winmm.dll"
if (-not (Test-Path -LiteralPath $ours)) { throw "payload\winmm.dll is missing - unzip the whole pack first." }
$oursHash = (Get-FileHash -LiteralPath $ours -Algorithm SHA256).Hash
if ((Test-Path -LiteralPath $dstWinmm) -and ((Get-FileHash -LiteralPath $dstWinmm -Algorithm SHA256).Hash -ne $oursHash)) {
  # a foreign winmm.dll (another mod). Keep it so Uninstall can restore it.
  $bak = "$dstWinmm.orig"
  if (-not (Test-Path -LiteralPath $bak)) { Copy-Item -LiteralPath $dstWinmm $bak -Force; Write-Host "Existing winmm.dll backed up as winmm.dll.orig" }
  else { Write-Warning "winmm.dll.orig already exists - leaving it as is." }
}

$rel = @()
Copy-Item -LiteralPath $ours $dstWinmm -Force; $rel += "winmm.dll"
$src = Join-Path $PSScriptRoot "payload\MFEVietnamese"
New-Item -ItemType Directory -Force (Join-Path $GameDir "MFEVietnamese") | Out-Null
foreach ($f in (Get-ChildItem -LiteralPath $src -File)) {
  Copy-Item -LiteralPath $f.FullName (Join-Path $GameDir "MFEVietnamese\$($f.Name)") -Force
  $rel += "MFEVietnamese\$($f.Name)"
}
# verify every copied file by hash
$bad = 0
foreach ($r in $rel) {
  $s = if ($r -eq "winmm.dll") { $ours } else { Join-Path $src (Split-Path $r -Leaf) }
  if ((Get-FileHash -LiteralPath (Join-Path $GameDir $r) -Algorithm SHA256).Hash -ne (Get-FileHash -LiteralPath $s -Algorithm SHA256).Hash) { Write-Warning "hash mismatch after copy: $r"; $bad++ }
}
if ($bad) { throw "Install verification failed ($bad file(s))." }
$rel | Set-Content -LiteralPath (Join-Path $GameDir $ManifestName) -Encoding ASCII

Write-Host ""
Write-Host "Installed the Midnight Fight Express Vietnamese pack into $GameDir ($($rel.Count) files, hashes verified)"
Write-Host "Start the game, open Settings > Language and pick 'Tieng Viet' (Vietnamese is the 10th language, after Portuguese (Brazil))."
