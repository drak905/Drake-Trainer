# Astral Ascent Vietnamese language pack - uninstaller.  Usage: powershell -ExecutionPolicy Bypass -File uninstall.ps1 [-GameDir "..."]
param([string]$GameDir = "")
$ErrorActionPreference = 'Stop'
$here    = Split-Path -Parent $MyInvocation.MyCommand.Path
$payload = Join-Path $here 'payload\dictionary_localisation_english.json'
$name = 'dictionary_localisation_english.json'
$ours = (Get-FileHash $payload -Algorithm SHA256).Hash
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
if (-not $GameDir) { $GameDir = Read-Host "Path of the Astral Ascent folder" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-Path (Join-Path $GameDir 'Astral Ascent.exe'))) { throw "'Astral Ascent.exe' not found in '$GameDir'." }
if (Get-Process -Name 'Astral Ascent' -ErrorAction SilentlyContinue) { throw "Close Astral Ascent first." }
$target = Join-Path $GameDir $name
$bak    = Join-Path $GameDir ($name + '.VANILLA')
if (-not (Test-Path $target)) { throw "$name not found in the game folder. Use Epic 'Verify' to restore it." }
$cur = (Get-FileHash $target -Algorithm SHA256).Hash
if ($cur -ne $ours) {
  Write-Warning "$name in the game folder is not this pack's file - left untouched."
  if (Test-Path $bak) { Write-Host "(An original copy is still there: $name.VANILLA)" }
  exit 0
}
if (-not (Test-Path $bak)) { throw "$name.VANILLA is missing, so the original cannot be restored. Use Epic 'Verify' (Manage > Verify) to get the English file back." }
Copy-Item $bak $target -Force
Remove-Item $bak -Force
Write-Host "Restored the original English file."
Write-Host "Done. (Save files and the trainer were never touched. If you chose the language English in the game, it shows English again.)"
