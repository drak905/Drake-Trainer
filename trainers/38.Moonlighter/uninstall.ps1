# Removes the Moonlighter trainer. The shared BepInEx core is removed only when no other plugin is left
# AND Moonlighter_core_manifest.txt shows that a pack of ours added it.
# Usage: uninstall.ps1 [-GameDir "D:\GOG Games\Moonlighter"]
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "Moonlighter.exe"
$GogId   = "2147483047"
$OwnManifestName  = "MoonlighterTrainer_install_manifest.txt"
$CoreManifestName = "Moonlighter_core_manifest.txt"
$OwnPlugin = "MoonlighterTrainer.dll"

function Find-Installed {
  foreach ($k in @("HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\$GogId", "HKLM:\SOFTWARE\GOG.com\Games\$GogId", "HKCU:\SOFTWARE\GOG.com\Games\$GogId")) {
    try { $p = (Get-ItemProperty $k -ErrorAction Stop).path; if ($p -and (Test-Path (Join-Path $p $OwnManifestName))) { return $p } } catch {}
  }
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("GOGGalaxy","GOG Galaxy\Games","GOG Games","GOG","Program Files (x86)\GOG Galaxy\Games","Program Files\GOG Galaxy\Games","Games","Games\GOG Galaxy","Games\GOG Games")) {
      $base = Join-Path $d.Root $rel
      if (-not (Test-Path $base)) { continue }
      foreach ($c in @($base) + @(Get-ChildItem $base -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })) {
        if (Test-Path (Join-Path $c $OwnManifestName)) { return $c }
        $p = Join-Path $c "Moonlighter"; if (Test-Path (Join-Path $p $OwnManifestName)) { return $p }
      }
    }
  }
  return ""
}
if (-not $GameDir) { $GameDir = Find-Installed }
if (-not $GameDir) { $GameDir = Read-Host "Drag the folder that contains '$ExeName' into this window and press Enter" }
$GameDir = $GameDir.Trim().Trim('"').TrimEnd('\')
if (Get-Process -Name "Moonlighter" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) { throw "Close the game first." }
$ownManifest  = Join-Path $GameDir $OwnManifestName
$coreManifest = Join-Path $GameDir $CoreManifestName
if (-not (Test-Path $ownManifest)) { throw "No trainer install manifest in '$GameDir' - nothing to remove." }

# the trainer itself and its config
Remove-Item (Join-Path $GameDir "BepInEx\plugins\$OwnPlugin") -Force -ErrorAction SilentlyContinue
Remove-Item (Join-Path $GameDir "BepInEx\config\com.drake.moonlighter.trainer.cfg") -Force -ErrorAction SilentlyContinue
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
