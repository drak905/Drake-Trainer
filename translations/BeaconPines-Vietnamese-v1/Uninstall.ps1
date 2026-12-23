# Removes the Beacon Pines Vietnamese Localization Pack. The shared BepInEx core is removed ONLY
# when no other plugin remains AND BeaconPines_core_manifest.txt shows that one of our packs added it.
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$ExeName = "Beacon Pines.exe"
$OwnManifestName  = "BeaconPinesVietnamese_install_manifest.txt"
$CoreManifestName = "BeaconPines_core_manifest.txt"
$OwnPluginDir = "BepInEx\plugins\BeaconPinesVietnamese"

function Find-Installed {
  $manifestDir = Join-Path $env:ProgramData "Epic\EpicGamesLauncher\Data\Manifests"
  if (Test-Path $manifestDir) {
    foreach ($f in Get-ChildItem $manifestDir -Filter "*.item" -ErrorAction SilentlyContinue) {
      try {
        $j = Get-Content $f.FullName -Raw -ErrorAction Stop | ConvertFrom-Json
        if ($j.InstallLocation -and (Test-Path (Join-Path $j.InstallLocation $OwnManifestName))) { return $j.InstallLocation }
      } catch {}
    }
  }
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("EpicGames","Epic Games","Program Files\Epic Games","Program Files (x86)\Epic Games","Games")) {
      $base = Join-Path $d.Root $rel
      if (-not (Test-Path $base)) { continue }
      foreach ($c in @($base) + @(Get-ChildItem $base -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })) {
        if (Test-Path (Join-Path $c $OwnManifestName)) { return $c }
      }
    }
  }
  return ""
}

if (-not $GameDir) { $GameDir = Find-Installed }
if (-not $GameDir -and -not $Quiet) { $GameDir = Read-Host "Drag the folder that contains '$ExeName' into this window and press Enter" }
if (-not $GameDir) { throw "Game folder not found automatically." }
$GameDir = $GameDir.Trim().Trim('"').TrimEnd('\')
if (Get-Process -Name "Beacon Pines" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) { throw "Close the game first." }

$ownManifest  = Join-Path $GameDir $OwnManifestName
$coreManifest = Join-Path $GameDir $CoreManifestName
if (-not (Test-Path $ownManifest)) { throw "No Vietnamese pack install manifest in '$GameDir' - nothing to remove." }

Remove-Item (Join-Path $GameDir $OwnPluginDir) -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item (Join-Path $GameDir "BepInEx\config\com.draketrainer.beaconpines.vi.cfg") -Force -ErrorAction SilentlyContinue
Remove-Item $ownManifest -Force

$others = @()
foreach ($d in @("BepInEx\plugins","BepInEx\patchers")) {
  $p = Join-Path $GameDir $d
  if (Test-Path $p) { $others += @(Get-ChildItem $p -Force -ErrorAction SilentlyContinue) }
}
if ($others.Count -gt 0) {
  Write-Host "Other BepInEx plugins found ($($others.Name -join ', ')) - shared BepInEx core kept so they continue working."
} elseif (-not (Test-Path $coreManifest)) {
  Write-Host "Shared BepInEx core was not installed by this pack - left untouched."
} else {
  $files = @(Get-Content $coreManifest)
  foreach ($r in $files) {
    $p = Join-Path $GameDir $r
    if (Test-Path $p -PathType Leaf) { Remove-Item $p -Force }
  }
  if ($files -contains "BepInEx\core\BepInEx.dll") { Remove-Item (Join-Path $GameDir "BepInEx") -Recurse -Force -ErrorAction SilentlyContinue }
  if ($files -match "^unstripped_corlib\\") { Remove-Item (Join-Path $GameDir "unstripped_corlib") -Recurse -Force -ErrorAction SilentlyContinue }
  Remove-Item $coreManifest -Force
  Write-Host "BepInEx core removed (no other plugin remained)."
}
Write-Host "Beacon Pines Vietnamese Localization Pack removed from $GameDir"
