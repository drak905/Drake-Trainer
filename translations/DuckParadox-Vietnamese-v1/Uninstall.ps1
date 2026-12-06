# Removes the Duck Paradox Vietnamese plugin and resets any saved Vietnamese language slot (>= 10)
# in Unity PlayerPrefs back to English (0). The shared BepInEx core is removed ONLY when no other plugin
# remains AND DuckParadox_core_manifest.txt shows that one of our packs added it.
# Usage: Uninstall.ps1 [-GameDir "E:\GOGGalaxy\Duck Paradox"] [-Quiet]
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$ExeName = "Duck Paradox.exe"
$GogId   = "1816031813"
$OwnManifestName  = "DuckParadoxVietnamese_install_manifest.txt"
$CoreManifestName = "DuckParadox_core_manifest.txt"
$PluginRel = "BepInEx\plugins\DuckParadoxVietnamese.dll"
$DataRel   = "BepInEx\plugins\DuckParadoxVI"
$PrefKey   = "HKCU:\Software\Magic Games\Duck Paradox"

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
        $p = Join-Path $c "Duck Paradox"; if (Test-Path (Join-Path $p $OwnManifestName)) { return $p }
      }
    }
  }
  return ""
}

if (-not $GameDir) { $GameDir = Find-Installed }
if (-not $GameDir -and -not $Quiet) { $GameDir = Read-Host "Drag the folder that contains '$ExeName' into this window and press Enter" }
if (-not $GameDir) { throw "Game folder not found automatically." }
$GameDir = $GameDir.Trim().Trim('"').TrimEnd('\')
if (Get-Process -Name "Duck Paradox" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) { throw "Close the game first." }

$ownManifest  = Join-Path $GameDir $OwnManifestName
$coreManifest = Join-Path $GameDir $CoreManifestName
if (-not (Test-Path $ownManifest)) { throw "No Vietnamese install manifest in '$GameDir' - nothing to remove." }

# ---- 1) Reset saved Vietnamese language slot in Unity PlayerPrefs back to English (0) ----
if (Test-Path $PrefKey) {
  try {
    $regItem = Get-Item $PrefKey
    $resetCount = 0
    foreach ($valName in $regItem.GetValueNames()) {
      if ($valName -match '^Lang(_h\d+)?$') {
        $val = (Get-ItemProperty -Path $PrefKey -Name $valName).$valName
        if ($val -is [int] -and $val -ge 10) {
          Set-ItemProperty -Path $PrefKey -Name $valName -Value 0 -Type DWord
          $resetCount++
        }
      }
    }
    if ($resetCount -gt 0) {
      Write-Host "Saved PlayerPrefs language slot reset to English (0) in '$PrefKey'."
    } else {
      Write-Host "No saved Vietnamese language slot (>= 10) found - registry left untouched."
    }
  } catch {
    Write-Warning "Could not inspect '$PrefKey': $($_.Exception.Message)"
  }
} else {
  Write-Host "No Duck Paradox PlayerPrefs registry key found - nothing to reset."
}

# ---- 2) Remove Vietnamese plugin & data ----
Remove-Item (Join-Path $GameDir $PluginRel) -Force -ErrorAction SilentlyContinue
Remove-Item (Join-Path $GameDir $DataRel) -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item (Join-Path $GameDir "BepInEx\config\drake.duckparadox.vietnamese.cfg") -Force -ErrorAction SilentlyContinue
Remove-Item $ownManifest -Force

# ---- 3) Remove shared BepInEx core only when nothing else remains ----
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
  Remove-Item $coreManifest -Force
  Write-Host "BepInEx core removed (no other plugin remained)."
}
Write-Host "Duck Paradox Vietnamese removed from $GameDir"
