# Removes everything install.ps1 added to Down in Bermuda (and restores a previously existing version.dll).
# Does not touch winmm.dll or the Vietnamese pack files.
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "DowninBermuda.exe"
$ManifestName = "DownInBermuda_Trainer_install_manifest.txt"
$Marker = "BM-TRAINER-DLL-MARKER"
if (-not $GameDir) {
  $man = Join-Path $env:ProgramData "Epic\EpicGamesLauncher\Data\Manifests"
  if (Test-Path $man) { foreach ($f in (Get-ChildItem $man -Filter *.item -ErrorAction SilentlyContinue)) { try { $j = Get-Content -Raw $f.FullName | ConvertFrom-Json; if ($j.InstallLocation -and (Test-Path -LiteralPath (Join-Path $j.InstallLocation $ManifestName))) { $GameDir = $j.InstallLocation; break } } catch {} } }
  if (-not $GameDir) {
    $jl = Join-Path $env:LOCALAPPDATA "com.epicgames.eglv2\installations.jsonl"
    if (Test-Path $jl) { foreach ($line in (Get-Content $jl -ErrorAction SilentlyContinue)) { foreach ($m in [regex]::Matches($line, '"(?:install_?[Ll]ocation|path)"\s*:\s*"([^"]+)"')) { $p = $m.Groups[1].Value.Replace('\\','\'); if (Test-Path -LiteralPath (Join-Path $p $ManifestName)) { $GameDir = $p; break } }; if ($GameDir) { break } } }
  }
  if (-not $GameDir) {
    foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
      foreach ($rel in @("EpicGames","Epic Games","Program Files\Epic Games","Games")) {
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
if (Get-Process -Name "DowninBermuda" -ErrorAction SilentlyContinue) { throw "Close the game first." }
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
# files the trainer wrote while running
foreach ($n in @("bermuda_trainer.log","bermuda_trainer.ini","bermuda_trainer_ui.ini","trainer_cmd.txt","trainer_menu_open.flag","trainer_dump.flag","bm_classdump.txt","bm_engine_dump.txt")) {
  Remove-Item -LiteralPath (Join-Path $GameDir $n) -Force -ErrorAction SilentlyContinue
}
Remove-Item -LiteralPath $manifest -Force
Write-Host "Trainer removed from $GameDir. The uninstaller does not touch your saves (progress added with the trainer stays in your save slot)."
