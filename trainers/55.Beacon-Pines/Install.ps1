# Installs the Beacon Pines offline trainer (BepInEx 5 x86 + HarmonyX plugin). Safe to re-run.
# Usage: Install.ps1 [-GameDir "D:\EpicGames\BeaconPinesFlvcp"] [-Quiet]
#
# Shared BepInEx core rule: the loader core is installed ONLY when missing.
#   core = winhttp.dll, doorstop_config.ini, .doorstop_version, BepInEx\core\
#   Files this pack adds to core are listed in BeaconPines_core_manifest.txt.
# Trainer files added: BepInEx\plugins\BeaconPinesTrainer.dll (listed in BeaconPinesTrainer_install_manifest.txt).
# No original game file is modified.
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$ExeName   = "Beacon Pines.exe"
$DataDir   = "Beacon Pines_Data"
$DllRel    = "$DataDir\Managed\Assembly-CSharp.dll"
$PluginRel = "BepInEx\plugins\BeaconPinesTrainer.dll"
$OwnManifestName  = "BeaconPinesTrainer_install_manifest.txt"
$CoreManifestName = "BeaconPines_core_manifest.txt"
# Epic Games Store build (Unity 2021.3.6f1 Mono x86). Any other build is refused.
$KnownExe = "212386637EE5820188A537F37D256D5A99476CDF281C5FA4867D5C276BABAA34"
$KnownDll = "2F925AD5157A570BA71853B6ACB004B478C336D7BEF4A1ED0BAF4691B81244FC"

function Test-GameDir([string]$p) {
  return ($p -and (Test-Path (Join-Path $p $ExeName)) -and (Test-Path (Join-Path $p $DllRel)))
}
function Find-Game {
  # 1. Epic Games Launcher manifests
  $manifestDir = Join-Path $env:ProgramData "Epic\EpicGamesLauncher\Data\Manifests"
  if (Test-Path $manifestDir) {
    foreach ($f in Get-ChildItem $manifestDir -Filter "*.item" -ErrorAction SilentlyContinue) {
      try {
        $j = Get-Content $f.FullName -Raw -ErrorAction Stop | ConvertFrom-Json
        if ($j.DisplayName -like "*Beacon Pines*" -or $j.InstallLocation -like "*BeaconPines*") {
          if ($j.InstallLocation -and (Test-GameDir $j.InstallLocation)) { return $j.InstallLocation }
        }
      } catch {}
    }
  }
  # 2. Common folders across fixed drives
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("EpicGames","Epic Games","Program Files\Epic Games","Program Files (x86)\Epic Games","Games","SteamLibrary\steamapps\common","Program Files (x86)\Steam\steamapps\common")) {
      $base = Join-Path $d.Root $rel
      if (-not (Test-Path $base)) { continue }
      foreach ($c in @($base) + @(Get-ChildItem $base -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })) {
        if (Test-GameDir $c) { return $c }
      }
    }
  }
  return ""
}

if (-not $GameDir) { $GameDir = Find-Game }
if (-not $GameDir -and -not $Quiet) { $GameDir = Read-Host "Game folder not found automatically. Drag the folder that contains '$ExeName' into this window and press Enter" }
if (-not $GameDir) { throw "Game folder not found automatically." }
$GameDir = $GameDir.Trim().Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$ExeName' / '$DllRel' not found in '$GameDir'." }
if (Get-Process -Name "Beacon Pines" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) { throw "Close the game first, then run the installer again." }

$hExe = (Get-FileHash (Join-Path $GameDir $ExeName) -Algorithm SHA256).Hash
$hDll = (Get-FileHash (Join-Path $GameDir $DllRel) -Algorithm SHA256).Hash
if ($hExe -ne $KnownExe -or $hDll -ne $KnownDll) {
  throw "This is not the Beacon Pines Epic build (Unity 2021.3.6f1 Mono x86) this pack was built for. Exe=$hExe Dll=$hDll. Nothing was changed."
}

$payload = Join-Path $PSScriptRoot "payload"
if (-not (Test-Path (Join-Path $payload $PluginRel))) { throw "payload\$PluginRel is missing - the pack is incomplete." }
$ownManifest  = Join-Path $GameDir $OwnManifestName
$coreManifest = Join-Path $GameDir $CoreManifestName

# ---- shared core: install only what is missing, never replace an existing file ----
$haveLoader = (Test-Path (Join-Path $GameDir "BepInEx\core\BepInEx.dll")) -and (Test-Path (Join-Path $GameDir "winhttp.dll"))
if ($haveLoader) {
  Write-Host "BepInEx core already present - keeping it, adding only the trainer plugin."
} else {
  Write-Host "Installing BepInEx 5 x86 core (missing files only)..."
  $coreAdded = @()
  if (Test-Path $coreManifest) { $coreAdded = @(Get-Content $coreManifest) }
  foreach ($f in Get-ChildItem $payload -Recurse -File -Force) {
    $r = $f.FullName.Substring($payload.Length + 1)
    if ($r -eq $PluginRel) { continue }
    $dst = Join-Path $GameDir $r
    if (Test-Path $dst) { continue }
    New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
    Copy-Item $f.FullName $dst -Force
    $coreAdded += $r
  }
  $coreAdded | Select-Object -Unique | Set-Content $coreManifest
}

# ---- trainer plugin ----
$dstPlugin = Join-Path $GameDir $PluginRel
New-Item -ItemType Directory -Force (Split-Path $dstPlugin) | Out-Null
Copy-Item (Join-Path $payload $PluginRel) $dstPlugin -Force
@($PluginRel) | Set-Content $ownManifest

Write-Host ""
Write-Host "Installed Beacon Pines Trainer into $GameDir"
Write-Host "Start the game normally (Epic Games Launcher or Beacon Pines.exe)."
Write-Host "Keys: F1 God Mode | F2 +32 Charms | F3 Unlim Jump | F4 Inf Charms | F5 Speed x2 | F6 ESP | F7 Instant Fish | F8 Zoom | F9 Chronicle | F10 Fast Text | F11/Ins Menu | F12 VI/EN"
Write-Host "Undo: close the game and run Uninstall.bat."
