# Removes everything install.ps1 added to Midnight Fight Express (and restores a previously existing winmm.dll from winmm.dll.orig).
# Does not touch version.dll or any trainer file.
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "MidnightFightExpress.exe"
$ManifestName = "MidnightFightExpress_Vietnamese_install_manifest.txt"
if (-not $GameDir) {
  foreach ($k in @("HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\2024445598","HKLM:\SOFTWARE\GOG.com\Games\2024445598")) {
    try { $p = (Get-ItemProperty $k -ErrorAction Stop).path; if ($p -and (Test-Path -LiteralPath (Join-Path $p $ManifestName))) { $GameDir = $p; break } } catch {}
  }
  if (-not $GameDir) {
    foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
      foreach ($rel in @("GOGGalaxy","GOG Galaxy\Games","GOG Games","Program Files (x86)\GOG Galaxy\Games","Games","EpicGames","Epic Games","SteamLibrary\steamapps\common","Program Files (x86)\Steam\steamapps\common")) {
        $root = Join-Path $d.Root $rel
        if (Test-Path -LiteralPath $root) { foreach ($c in (Get-ChildItem -LiteralPath $root -Directory -ErrorAction SilentlyContinue)) { if (Test-Path -LiteralPath (Join-Path $c.FullName $ManifestName)) { $GameDir = $c.FullName; break } } }
        if ($GameDir) { break }
      }
      if ($GameDir) { break }
    }
  }
}
if (-not $GameDir) { $GameDir = Read-Host "Paste (or drag in) the folder that contains '$ExeName'" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (Get-Process -Name "MidnightFightExpress" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($GameDir, [StringComparison]::OrdinalIgnoreCase) }) { throw "Close the game first." }
$manifest = Join-Path $GameDir $ManifestName
if (-not (Test-Path -LiteralPath $manifest)) { throw "No install manifest in '$GameDir' - nothing to remove." }

foreach ($r in (Get-Content -LiteralPath $manifest | Where-Object { $_ })) {
  $p = Join-Path $GameDir $r
  if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force }
}
$bak = Join-Path $GameDir "winmm.dll.orig"
if (Test-Path -LiteralPath $bak) { Move-Item -LiteralPath $bak (Join-Path $GameDir "winmm.dll") -Force; Write-Host "Restored your previous winmm.dll" }
$d = Join-Path $GameDir "MFEVietnamese"
if (Test-Path -LiteralPath $d) {
  Get-ChildItem -LiteralPath $d -File -Filter "mfe_vi*.log" -ErrorAction SilentlyContinue | Remove-Item -Force
  Get-ChildItem -LiteralPath $d -File -Filter "mvi_*.flag" -ErrorAction SilentlyContinue | Remove-Item -Force
  if (-not (Get-ChildItem -LiteralPath $d -Force)) { Remove-Item -LiteralPath $d -Force }
}
Remove-Item -LiteralPath $manifest -Force
Write-Host "Vietnamese pack removed from $GameDir."
