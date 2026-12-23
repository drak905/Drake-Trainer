# Installs the Dungeon Clawler offline trainer (BepInEx 5 + HarmonyX plugin). Safe to re-run.
# Usage: Install.ps1 [-GameDir "D:\EpicGames\DungeonClawlerm2nTm"] [-Quiet]
#
# Shared BepInEx core rule: the loader core is installed ONLY when missing.
#   core = winhttp.dll, doorstop_config.ini, .doorstop_version, BepInEx\core\
#   Files this pack adds to core are listed in DungeonClawler_core_manifest.txt.
# Trainer files added: BepInEx\plugins\DungeonClawlerTrainer.dll (listed in DungeonClawlerTrainer_install_manifest.txt).
# No original game file is modified.
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$ExeName   = "Dungeon Clawler.exe"
$DataDir   = "Dungeon Clawler_Data"
$DllRel    = "$DataDir\Managed\DungeonClawler.dll"
$PluginRel = "BepInEx\plugins\DungeonClawlerTrainer.dll"
$OwnManifestName  = "DungeonClawlerTrainer_install_manifest.txt"
$CoreManifestName = "DungeonClawler_core_manifest.txt"
# Epic Games Store build (Unity 6000.0.58f2 Mono x64). Any other build is refused.
$KnownExe = "DE4791C7768342425FE292AC53E7FB05D18877C628FE884D79D6B7310EF91C1B"
$KnownDll = "1C85302725C55C26C93006EA9BE6490C25E8C594434D9B5E5103BD5FF739816A"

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
        if ($j.DisplayName -like "*Dungeon Clawler*" -or $j.InstallLocation -like "*DungeonClawler*") {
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
if (Get-Process -Name "Dungeon Clawler" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) { throw "Close the game first, then run the installer again." }

$hExe = (Get-FileHash (Join-Path $GameDir $ExeName) -Algorithm SHA256).Hash
$hDll = (Get-FileHash (Join-Path $GameDir $DllRel) -Algorithm SHA256).Hash
if ($hExe -ne $KnownExe -or $hDll -ne $KnownDll) {
  throw "This is not the Dungeon Clawler Epic build (Unity 6000.0.58f2 Mono x64) this pack was built for. Exe=$hExe Dll=$hDll. Nothing was changed."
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
  Write-Host "Installing BepInEx core (missing files only)..."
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
Write-Host "Installed Dungeon Clawler Trainer into $GameDir"
Write-Host "Start the game normally (Epic Games Launcher or Dungeon Clawler.exe)."
Write-Host "Keys: F1 God Mode | F2 +500 Gold | F3 Unlim Drops | F4 Unlim Money | F5 Speed x2 | F6 ESP | F7 1-Hit Kill | F8 Super Stats | F9 Heal | F10 +3 Items | F11/Ins Menu | F12 EN/VI"
Write-Host "Undo: close the game and run Uninstall.bat."
