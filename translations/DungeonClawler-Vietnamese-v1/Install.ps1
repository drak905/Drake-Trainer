# Installs the Dungeon Clawler Vietnamese localization pack (BepInEx 5 + I2.Loc runtime plugin + Noto Sans SDF fonts).
# Shares BepInEx core manifest (DungeonClawler_core_manifest.txt) with Dungeon Clawler Trainer.
# No original game file is modified.
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$ExeName   = "Dungeon Clawler.exe"
$DataDir   = "Dungeon Clawler_Data"
$DllRel    = "$DataDir\Managed\DungeonClawler.dll"
$PluginDirRel = "BepInEx\plugins\DungeonClawlerVietnamese"
$OwnManifestName  = "DungeonClawlerVietnamese_install_manifest.txt"
$CoreManifestName = "DungeonClawler_core_manifest.txt"
$KnownExe = "DE4791C7768342425FE292AC53E7FB05D18877C628FE884D79D6B7310EF91C1B"
$KnownDll = "1C85302725C55C26C93006EA9BE6490C25E8C594434D9B5E5103BD5FF739816A"

function Test-GameDir([string]$p) {
  return ($p -and (Test-Path (Join-Path $p $ExeName)) -and (Test-Path (Join-Path $p $DllRel)))
}
function Find-Game {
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
if (-not (Test-Path (Join-Path $payload "$PluginDirRel\DungeonClawlerVietnamese.dll"))) { throw "payload\$PluginDirRel is missing - the pack is incomplete." }
$ownManifest  = Join-Path $GameDir $OwnManifestName
$coreManifest = Join-Path $GameDir $CoreManifestName

# ---- shared core: install only what is missing ----
$haveLoader = (Test-Path (Join-Path $GameDir "BepInEx\core\BepInEx.dll")) -and (Test-Path (Join-Path $GameDir "winhttp.dll"))
if ($haveLoader) {
  Write-Host "BepInEx core already present - keeping it, adding only the Vietnamese pack."
} else {
  Write-Host "Installing BepInEx core (missing files only)..."
  $coreAdded = @()
  if (Test-Path $coreManifest) { $coreAdded = @(Get-Content $coreManifest) }
  foreach ($f in Get-ChildItem $payload -Recurse -File -Force) {
    $r = $f.FullName.Substring($payload.Length + 1)
    if ($r -like "$PluginDirRel\*") { continue }
    $dst = Join-Path $GameDir $r
    if (Test-Path $dst) { continue }
    New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
    Copy-Item $f.FullName $dst -Force
    $coreAdded += $r
  }
  $coreAdded | Select-Object -Unique | Set-Content $coreManifest
}

# ---- Vietnamese plugin + fonts + strings ----
$ownAdded = @()
$srcDir = Join-Path $payload $PluginDirRel
foreach ($f in Get-ChildItem $srcDir -Recurse -File -Force) {
  $r = $f.FullName.Substring($payload.Length + 1)
  $dst = Join-Path $GameDir $r
  New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
  Copy-Item $f.FullName $dst -Force
  $ownAdded += $r
}
$ownAdded | Set-Content $ownManifest

Write-Host ""
Write-Host "Installed Dungeon Clawler Vietnamese v1 into $GameDir"
Write-Host "Game launches in Tieng Viet automatically (can also switch in Options -> Language)."
Write-Host "Undo: close the game and run Uninstall.bat."
