# Cleanly removes the FRAMED Collection Vietnamese UI pack without altering any original file.
# Usage: Uninstall.ps1 [-GameDir "E:\GOGGalaxy\FRAMED Collection"] [-Quiet]
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"

$GogId        = "1974250642"
$ManifestName = "FramedVietnamese_install_manifest.txt"

function Find-Installed {
  foreach ($k in @(
    "HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\$GogId",
    "HKLM:\SOFTWARE\GOG.com\Games\$GogId",
    "HKCU:\SOFTWARE\GOG.com\Games\$GogId"
  )) {
    try {
      $p = (Get-ItemProperty $k -ErrorAction Stop).path
      if ($p -and (Test-Path (Join-Path $p $ManifestName))) { return $p }
    } catch {}
  }
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @(
      "GOGGalaxy",
      "GOG Galaxy\Games",
      "GOG Games",
      "GOG",
      "Program Files (x86)\GOG Galaxy\Games",
      "Program Files\GOG Galaxy\Games",
      "Program Files (x86)\Steam\steamapps\common",
      "SteamLibrary\steamapps\common",
      "Games",
      "Games\GOG Galaxy",
      "Games\GOG Games"
    )) {
      $base = Join-Path $d.Root $rel
      if (-not (Test-Path $base)) { continue }
      foreach ($c in @($base) + @(Get-ChildItem $base -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })) {
        if (Test-Path (Join-Path $c $ManifestName)) { return $c }
        $p = Join-Path $c "FRAMED Collection"
        if (Test-Path (Join-Path $p $ManifestName)) { return $p }
      }
    }
  }
  return ""
}

if (-not $GameDir) { $GameDir = Find-Installed }
if (-not $GameDir -and -not $Quiet) {
  $GameDir = Read-Host "Drag the installed FRAMED Collection folder here and press Enter"
}
if (-not $GameDir) { throw "Installed FRAMED Collection folder not found automatically." }

$GameDir = $GameDir.Trim().Trim('"').TrimEnd('\')
if ((Split-Path $GameDir -Leaf) -ieq "bin" -and (Test-Path (Join-Path (Split-Path $GameDir -Parent) $ManifestName))) {
  $GameDir = Split-Path $GameDir -Parent
}

if (Get-Process -Name "Framed" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) {
  throw "Close FRAMED Collection first, then run Uninstall.bat again."
}

$manifest = Join-Path $GameDir $ManifestName
if (-not (Test-Path $manifest)) {
  throw "No Vietnamese UI install manifest ($ManifestName) found in '$GameDir' - nothing removed."
}

foreach ($rel in @(Get-Content $manifest -Encoding UTF8)) {
  $r = $rel.Trim()
  if (-not $r) { continue }
  $target = Join-Path $GameDir $r
  if (Test-Path $target) { Remove-Item $target -Force }
}
Remove-Item $manifest -Force

$modRoot = Join-Path $GameDir "assets\mod"
if ((Test-Path $modRoot) -and ((Get-ChildItem $modRoot -Recurse -File -Force -ErrorAction SilentlyContinue).Count -eq 0)) {
  Remove-Item $modRoot -Recurse -Force -ErrorAction SilentlyContinue
}
$assetsRoot = Join-Path $GameDir "assets"
if ((Test-Path $assetsRoot) -and ((Get-ChildItem $assetsRoot -Force -ErrorAction SilentlyContinue).Count -eq 0)) {
  Remove-Item $assetsRoot -Force -ErrorAction SilentlyContinue
}

Write-Host "FRAMED Collection Vietnamese UI Pack removed from $GameDir"
