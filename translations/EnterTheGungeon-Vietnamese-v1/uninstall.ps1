# Removes the Enter the Gungeon Vietnamese plugin and sets a saved Vietnamese language back to English.
# The shared BepInEx core is removed only when no other plugin is left.
# Usage: uninstall.ps1 [-GameDir "D:\Games\EnterTheGungeon"] [-SaveDir "<folder with Slot*.options>"]
param([string]$GameDir = "", [string]$SaveDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "EtG.exe"
$OwnManifestName  = "EtGVietnamese_install_manifest.txt"
$CoreManifestName = "EtG_core_manifest.txt"
$PluginDirRel = "BepInEx\plugins\EtGVietnamese"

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
if (-not (Test-Path $ownManifest)) { throw "No Vietnamese install manifest in '$GameDir' - nothing to remove." }

# ---- 1) saved language back to English (backup first, hash-checked) ----
if (-not $SaveDir) { $SaveDir = Join-Path $env:USERPROFILE "AppData\LocalLow\Dodge Roll\Enter the Gungeon" }
$reset = 0
if (Test-Path $SaveDir) {
  $opts = @(Get-ChildItem $SaveDir -Filter "Slot*.options" -File -ErrorAction SilentlyContinue)
  $need = @($opts | Where-Object { (Get-Content $_.FullName -Raw) -match '"m_currentLanguage"\s*:\s*"RUBEL_TEST"' })
  if ($need.Count -gt 0) {
    $bk = Join-Path $GameDir ("EtGVietnamese_options_backup\" + (Get-Date -Format "yyyyMMdd-HHmmss"))
    New-Item -ItemType Directory -Force $bk | Out-Null
    foreach ($o in $opts) {
      Copy-Item $o.FullName (Join-Path $bk $o.Name) -Force
      $h1 = (Get-FileHash $o.FullName -Algorithm SHA256).Hash; $h2 = (Get-FileHash (Join-Path $bk $o.Name) -Algorithm SHA256).Hash
      if ($h1 -ne $h2) { throw "Backup of $($o.Name) does not match the original - nothing was changed." }
    }
    foreach ($o in $need) {
      $txt = [IO.File]::ReadAllText($o.FullName)
      $new = [regex]::Replace($txt, '("m_currentLanguage"\s*:\s*)"RUBEL_TEST"', '$1"ENGLISH"')
      [IO.File]::WriteAllText($o.FullName, $new, (New-Object Text.UTF8Encoding($false)))
      $reset++
    }
    Write-Host "Saved language set back to English in $reset options file(s). Backup: $bk"
  } else { Write-Host "No saved Vietnamese language found - options files untouched." }
} else { Write-Host "No save folder found ($SaveDir) - nothing to reset." }

# ---- 2) remove the plugin ----
Remove-Item (Join-Path $GameDir $PluginDirRel) -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item $ownManifest -Force

# ---- 3) shared core only when nothing else is left ----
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
  foreach ($r in $files) { $p = Join-Path $GameDir $r; if (Test-Path $p) { Remove-Item $p -Force } }
  if ($files -contains "BepInEx\core\BepInEx.dll") { Remove-Item (Join-Path $GameDir "BepInEx") -Recurse -Force -ErrorAction SilentlyContinue }
  Remove-Item $coreManifest -Force
  Write-Host "BepInEx core removed (no other plugin was installed)."
}
Write-Host "Vietnamese plugin removed from $GameDir"
