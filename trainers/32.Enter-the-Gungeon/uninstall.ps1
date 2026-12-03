# Removes the Enter the Gungeon trainer. The shared BepInEx core is removed only when no other plugin is left
# AND EtG_core_manifest.txt shows that a pack of ours added it.
# Usage: uninstall.ps1 [-GameDir "D:\Games\EnterTheGungeon"]
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "EtG.exe"
$OwnManifestName  = "EtGTrainer_install_manifest.txt"
$CoreManifestName = "EtG_core_manifest.txt"
$OwnPlugin = "EtGTrainer.dll"

function Find-Installed {
  $mdir = Join-Path $env:ProgramData "Epic\EpicGamesLauncher\Data\Manifests"
  if (Test-Path $mdir) {
    foreach ($f in Get-ChildItem $mdir -Filter *.item -ErrorAction SilentlyContinue) {
      try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json; if ($j.InstallLocation -and (Test-Path (Join-Path $j.InstallLocation $OwnManifestName))) { return $j.InstallLocation } } catch {}
    }
  }
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("EpicGames","Epic Games","Program Files\Epic Games","Program Files (x86)\Epic Games","Games","Games\Epic Games")) {
      $base = Join-Path $d.Root $rel
      if (-not (Test-Path $base)) { continue }
      foreach ($c in @($base) + @(Get-ChildItem $base -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })) {
        if (Test-Path (Join-Path $c $OwnManifestName)) { return $c }
        foreach ($leaf in @("EnterTheGungeon","Enter the Gungeon")) { $p = Join-Path $c $leaf; if (Test-Path (Join-Path $p $OwnManifestName)) { return $p } }
      }
    }
  }
  return ""
}
if (-not $GameDir) { $GameDir = Find-Installed }
if (-not $GameDir) { $GameDir = Read-Host "Drag the folder that contains '$ExeName' into this window and press Enter" }
$GameDir = $GameDir.Trim().Trim('"').TrimEnd('\')
if (Get-Process -Name "EtG" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) { throw "Close the game first." }
$ownManifest  = Join-Path $GameDir $OwnManifestName
$coreManifest = Join-Path $GameDir $CoreManifestName
if (-not (Test-Path $ownManifest)) { throw "No trainer install manifest in '$GameDir' - nothing to remove." }

# the trainer itself and its config
Remove-Item (Join-Path $GameDir "BepInEx\plugins\$OwnPlugin") -Force -ErrorAction SilentlyContinue
Remove-Item (Join-Path $GameDir "BepInEx\config\com.drake.etg.trainer.cfg") -Force -ErrorAction SilentlyContinue
Remove-Item $ownManifest -Force

# other plugins left?
$others = @()
foreach ($d in @("BepInEx\plugins","BepInEx\patchers")) {
  $p = Join-Path $GameDir $d
  if (Test-Path $p) { $others += @(Get-ChildItem $p -Force -ErrorAction SilentlyContinue) }
}
if ($others.Count -gt 0) {
  Write-Host "Other BepInEx plugins found ($($others.Name -join ', ')) - the shared BepInEx core is kept so they keep working."
} elseif (-not (Test-Path $coreManifest)) {
  Write-Host "The BepInEx core was not installed by this pack - left as it is."
} else {
  $files = @(Get-Content $coreManifest)
  foreach ($r in $files) {
    $p = Join-Path $GameDir $r
    if (Test-Path $p -PathType Leaf) { Remove-Item $p -Force }
  }
  # the whole BepInEx folder (log, config, cache) only when this pack created the loader
  if ($files -contains "BepInEx\core\BepInEx.dll") { Remove-Item (Join-Path $GameDir "BepInEx") -Recurse -Force -ErrorAction SilentlyContinue }
  Remove-Item $coreManifest -Force
  Write-Host "BepInEx core removed (no other plugin was installed)."
}
Write-Host "Trainer removed from $GameDir"
