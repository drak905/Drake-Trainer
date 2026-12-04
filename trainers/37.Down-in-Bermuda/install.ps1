# Down in Bermuda - Trainer v1.0 installer (version.dll proxy). Safe to re-run.
# Usage: install.ps1 [-GameDir "E:\EpicGames\DownInBermuda"]
# Touches only: version.dll (+ version.dll.orig if another mod already used that name) and
# DownInBermuda_Trainer_install_manifest.txt. Never touches winmm.dll / BermudaVietnamese\,
# so this pack and the Vietnamese pack install and uninstall in any order.
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "DowninBermuda.exe"
$ManifestName = "DownInBermuda_Trainer_install_manifest.txt"
$Marker = "BM-TRAINER-DLL-MARKER"
$RefHash = "04CC5F6E6F54423BA2E41CFF23C37193486B869561A8AE5B5A7BC55DCC05A418"   # GameAssembly.dll of the tested build (Unity 6000.3.26f1)

function Test-GameDir([string]$p) {
  return ($p -and (Test-Path -LiteralPath (Join-Path $p $ExeName)) -and (Test-Path -LiteralPath (Join-Path $p "GameAssembly.dll")) -and (Test-Path -LiteralPath (Join-Path $p "DowninBermuda_Data")))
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
  $man = Join-Path $env:ProgramData "Epic\EpicGamesLauncher\Data\Manifests"
  if (Test-Path $man) {
    foreach ($f in (Get-ChildItem $man -Filter *.item -ErrorAction SilentlyContinue)) {
      try { $j = Get-Content -Raw $f.FullName | ConvertFrom-Json; if ($j.InstallLocation -and (Test-GameDir $j.InstallLocation)) { return $j.InstallLocation } } catch {}
    }
  }
  $jl = Join-Path $env:LOCALAPPDATA "com.epicgames.eglv2\installations.jsonl"
  if (Test-Path $jl) {
    foreach ($line in (Get-Content $jl -ErrorAction SilentlyContinue)) {
      foreach ($m in [regex]::Matches($line, '"(?:install_?[Ll]ocation|path)"\s*:\s*"([^"]+)"')) {
        $p = $m.Groups[1].Value.Replace('\\','\'); if (Test-GameDir $p) { return $p }
      }
    }
  }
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
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("EpicGames","Epic Games","Program Files\Epic Games","Games","GOGGalaxy","GOG Games","SteamLibrary\steamapps\common","Program Files (x86)\Steam\steamapps\common")) {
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
if (-not (Test-GameDir $GameDir)) { throw "'$ExeName' / 'GameAssembly.dll' / 'DowninBermuda_Data' not found in '$GameDir'. This pack is for the Windows build of Down in Bermuda." }
if (Get-Process -Name "DowninBermuda" -ErrorAction SilentlyContinue) { throw "Close the game first, then run the installer again." }

$h = (Get-FileHash -LiteralPath (Join-Path $GameDir "GameAssembly.dll") -Algorithm SHA256).Hash
if ($h -ne $RefHash) {
  Write-Warning "GameAssembly.dll differs from the tested build. The trainer finds every function by name and disables what it cannot find,"
  Write-Warning "so it should not crash the game, but some features may not work. Details end up in bermuda_trainer.log."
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
Write-Host "Installed the Down in Bermuda trainer into $GameDir (version.dll, hash verified)."
Write-Host "Start the game, load a save and press F9 (or Insert) to open the trainer menu."
Write-Host "IMPORTANT: back up your save first (see README). Some features can unlock Epic achievements."
