# Removes everything install.ps1 added to Midnight Fight Express (and restores a previously existing version.dll).
# Does not touch winmm.dll or the Vietnamese pack files (MFEVietnamese\).
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "MidnightFightExpress.exe"
$ManifestName = "MidnightFightExpress_Trainer_install_manifest.txt"
$Marker = "MFE-TRAINER-DLL-MARKER"
if (-not $GameDir) {
  foreach ($k in @("HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\2024445598","HKLM:\SOFTWARE\GOG.com\Games\2024445598")) {
    try { $v = Get-ItemProperty $k -ErrorAction Stop; if ($v.path -and (Test-Path -LiteralPath (Join-Path $v.path $ManifestName))) { $GameDir = $v.path; break } } catch {}
  }
  if (-not $GameDir) {
    foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
      foreach ($rel in @("GOGGalaxy","GOG Games","GOG Galaxy\Games","Program Files (x86)\GOG Galaxy\Games","Games")) {
        $root = Join-Path $d.Root $rel
        if (Test-Path -LiteralPath $root) { foreach ($c in (Get-ChildItem -LiteralPath $root -Directory -ErrorAction SilentlyContinue)) { if (Test-Path -LiteralPath (Join-Path $c.FullName $ManifestName)) { $GameDir = $c.FullName; break } } }
        if ($GameDir) { break }
      }
      if ($GameDir) { break }
    }
  }
}
if (-not $GameDir) { $GameDir = Read-Host "Paste the folder that contains '$ExeName'" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (Get-Process -Name "MidnightFightExpress" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($GameDir, [StringComparison]::OrdinalIgnoreCase) }) { throw "Close the game first." }
$manifest = Join-Path $GameDir $ManifestName
if (-not (Test-Path -LiteralPath $manifest)) { throw "No install manifest in '$GameDir' - nothing to remove." }

foreach ($r in (Get-Content -LiteralPath $manifest | Where-Object { $_ })) {
  $p = Join-Path $GameDir $r
  # only delete a version.dll that is really ours
  if (Test-Path -LiteralPath $p) {
    if ($r -eq "version.dll") {
      $txt = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($p))
      if (-not $txt.Contains($Marker)) { Write-Warning "version.dll is not the trainer (replaced by another mod?) - left in place."; continue }
    }
    Remove-Item -LiteralPath $p -Force
  }
}
$bak = Join-Path $GameDir "version.dll.orig"
if ((Test-Path -LiteralPath $bak) -and -not (Test-Path -LiteralPath (Join-Path $GameDir "version.dll"))) {
  Move-Item -LiteralPath $bak (Join-Path $GameDir "version.dll") -Force; Write-Host "Restored your previous version.dll"
}
# files the trainer wrote while running (its own folder only)
$td = Join-Path $GameDir "MFETrainer"
foreach ($n in @("mfe_trainer.log","mfe_trainer.ini","mfe_trainer_ui.ini","trainer_cmd.txt","trainer_menu_open.flag","trainer_dump.flag","mfe_classdump.txt","mfe_engine_dump.txt")) {
  Remove-Item -LiteralPath (Join-Path $td $n) -Force -ErrorAction SilentlyContinue
}
if ((Test-Path -LiteralPath $td) -and -not (Get-ChildItem -LiteralPath $td -Force)) { Remove-Item -LiteralPath $td -Force }
Remove-Item -LiteralPath $manifest -Force
Write-Host "Trainer removed from $GameDir. The uninstaller does not touch your saves (progress added with the trainer stays in your save slot)."
