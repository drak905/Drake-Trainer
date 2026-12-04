# Down in Bermuda - Vietnamese language pack installer (winmm.dll proxy). Safe to re-run.
# Usage: install.ps1 [-GameDir "E:\EpicGames\DownInBermuda"]
# Touches only: winmm.dll, BermudaVietnamese\strings_vi.tsv, DownInBermuda_Vietnamese_install_manifest.txt.
# Never touches version.dll / the trainer files, so this pack and the Down in Bermuda trainer install and uninstall in any order.
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "DowninBermuda.exe"
$ManifestName = "DownInBermuda_Vietnamese_install_manifest.txt"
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
  # 1) Epic Games Launcher: old manifests (*.item) and the new launcher's installations.jsonl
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
    foreach ($rel in @("EpicGames","Epic Games","Program Files\Epic Games","Games","GOGGalaxy","GOG Games","SteamLibrary\steamapps\common","Program Files (x86)\Steam\steamapps\common")) {
      $r = Find-InFolder (Join-Path $d.Root $rel) 1; if ($r) { return $r }
    }
  }
  return ""
}

if (-not $GameDir) { $GameDir = Find-Game }
if (-not $GameDir) { $GameDir = Read-Host "Game folder not found automatically. Paste the folder that contains '$ExeName'" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$ExeName' / 'GameAssembly.dll' / 'DowninBermuda_Data' not found in '$GameDir'. This pack is for the Windows build of Down in Bermuda." }
if (Get-Process -Name "DowninBermuda" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($GameDir, [StringComparison]::OrdinalIgnoreCase) }) { throw "Close the game first, then run the installer again." }

$h = (Get-FileHash -LiteralPath (Join-Path $GameDir "GameAssembly.dll") -Algorithm SHA256).Hash
if ($h -ne $RefHash) {
  Write-Warning "GameAssembly.dll differs from the tested build. The pack finds every function by name and skips what it cannot find, so it should not crash the game,"
  Write-Warning "but Vietnamese may be incomplete or not appear. Details end up in bermuda_vi.log."
}

$dstWinmm = Join-Path $GameDir "winmm.dll"
$ours = Join-Path $PSScriptRoot "payload\winmm.dll"
if (-not (Test-Path -LiteralPath $ours)) { throw "payload\winmm.dll is missing - unzip the whole pack first." }
$oursHash = (Get-FileHash -LiteralPath $ours -Algorithm SHA256).Hash
if ((Test-Path -LiteralPath $dstWinmm) -and ((Get-FileHash -LiteralPath $dstWinmm -Algorithm SHA256).Hash -ne $oursHash)) {
  # a foreign winmm.dll (another mod). Keep it so Uninstall can restore it.
  $bak = "$dstWinmm.pre-vi"
  if (-not (Test-Path -LiteralPath $bak)) { Copy-Item -LiteralPath $dstWinmm $bak -Force; Write-Host "Existing winmm.dll backed up as winmm.dll.pre-vi" }
  else { Write-Warning "winmm.dll.pre-vi already exists - leaving it as is." }
}

$rel = @()
Copy-Item -LiteralPath $ours $dstWinmm -Force; $rel += "winmm.dll"
$src = Join-Path $PSScriptRoot "payload\BermudaVietnamese"
New-Item -ItemType Directory -Force (Join-Path $GameDir "BermudaVietnamese") | Out-Null
foreach ($f in (Get-ChildItem -LiteralPath $src -File)) {
  Copy-Item -LiteralPath $f.FullName (Join-Path $GameDir "BermudaVietnamese\$($f.Name)") -Force
  $rel += "BermudaVietnamese\$($f.Name)"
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
Write-Host "Installed the Down in Bermuda Vietnamese pack into $GameDir ($($rel.Count) files, hashes verified)"
Write-Host "Start the game, open Options > Language and pick 'Tieng Viet' (the slot that used to be Francais (Canada))."
