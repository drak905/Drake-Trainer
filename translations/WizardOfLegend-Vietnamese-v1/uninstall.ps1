# Removes everything install.ps1 added. BepInEx itself is removed only if this pack installed it AND no other BepInEx mod
# is in the game folder. The saved game language is never "Vietnamese" on disk (the plugin keeps English in GameSettings.gs
# and its own choice in BepInEx\config), so nothing in your settings or saves has to be repaired: after removal the
# game opens in English.
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "Wizard of Legend.exe"
$ManifestName = "WolVietnamese_install_manifest.txt"
if (-not $GameDir) {
  foreach ($f in (Get-ChildItem "$env:ProgramData\Epic\EpicGamesLauncher\Data\Manifests\*.item" -ErrorAction SilentlyContinue)) {
    try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json; if ($j.LaunchExecutable -eq $ExeName -and (Test-Path -LiteralPath (Join-Path $j.InstallLocation $ManifestName))) { $GameDir = $j.InstallLocation } } catch {}
  }
}
if (-not $GameDir) {
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("EpicGames\WizardofLegend","Epic Games\WizardofLegend","Program Files\Epic Games\WizardofLegend","Games\WizardofLegend","SteamLibrary\steamapps\common\Wizard of Legend","Program Files (x86)\Steam\steamapps\common\Wizard of Legend")) {
      if (Test-Path -LiteralPath (Join-Path (Join-Path $d.Root $rel) $ManifestName)) { $GameDir = Join-Path $d.Root $rel }
    }
  }
}
if (-not $GameDir) { $GameDir = Read-Host "Paste the folder that contains '$ExeName'" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (Get-Process ([IO.Path]::GetFileNameWithoutExtension($ExeName)) -ErrorAction SilentlyContinue) { throw "Close the game first." }
$manifest = Join-Path $GameDir $ManifestName
if (-not (Test-Path -LiteralPath $manifest)) { throw "No install manifest in '$GameDir' - nothing to remove." }

$all = Get-Content -LiteralPath $manifest
$ownsBep = $all -contains "#BEPINEX_INSTALLED_BY_THIS_PACK"
$files = $all | Where-Object { $_ -and -not $_.StartsWith("#") }
# another BepInEx mod = any plugin folder/dll that is not ours, or another pack's manifest
$plugins = Join-Path $GameDir "BepInEx\plugins"
$otherMods = [bool](Get-ChildItem -LiteralPath $GameDir -Filter "*_install_manifest.txt" -File -ErrorAction SilentlyContinue | Where-Object { $_.Name -ne $ManifestName })
if (-not $otherMods -and (Test-Path -LiteralPath $plugins)) {
  $otherMods = [bool](Get-ChildItem -LiteralPath $plugins -Force -ErrorAction SilentlyContinue | Where-Object { $_.Name -ne "WolVietnamese" })
}

# 1) files of the plugin (and of BepInEx when we own it and nobody else uses it)
foreach ($r in $files) {
  $isBep = ($r -like "BepInEx\core\*") -or ($r -in @("winhttp.dll","doorstop_config.ini",".doorstop_version"))
  if ($isBep -and ($otherMods -or -not $ownsBep)) { continue }
  $p = Join-Path $GameDir $r
  if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force }
}
# 2) files the plugin / BepInEx made while running
foreach ($x in @("BepInEx\config\com.drake.wol.vietnamese.cfg","BepInEx\plugins\WolVietnamese\vi_cmd.txt","BepInEx\plugins\WolVietnamese\vi_selftest_report.json")) {
  Remove-Item -LiteralPath (Join-Path $GameDir $x) -Force -ErrorAction SilentlyContinue
}
if (Test-Path -LiteralPath (Join-Path $GameDir "BepInEx\plugins\WolVietnamese")) { Remove-Item -LiteralPath (Join-Path $GameDir "BepInEx\plugins\WolVietnamese") -Recurse -Force }
if ($ownsBep -and -not $otherMods) {
  foreach ($o in @("winhttp.dll","doorstop_config.ini")) { $p = Join-Path $GameDir "$o.orig"; if (Test-Path -LiteralPath $p) { Move-Item -LiteralPath $p (Join-Path $GameDir $o) -Force } }
  Remove-Item -LiteralPath (Join-Path $GameDir "BepInEx") -Recurse -Force -ErrorAction SilentlyContinue   # only logs/cache/config that BepInEx itself made
}
Remove-Item -LiteralPath $manifest -Force

Write-Host "Your saves and GameSettings.gs were not touched (the plugin never stores Vietnamese there; the game opens in English)."
Write-Host "Vietnamese language pack removed from $GameDir"
