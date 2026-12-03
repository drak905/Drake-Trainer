# Enter the Gungeon - Offline Trainer installer (BepInEx 5 + plugin). Safe to re-run.
# Usage: install.ps1 [-GameDir "D:\Games\EnterTheGungeon"]
#
# Shared BepInEx core (same rule as the Vietnamese pack): the core is installed ONLY if it is missing.
#   core = winhttp.dll, doorstop_config.ini (stock), .doorstop_version, BepInEx\core\
#   Files this pack adds are listed in EtG_core_manifest.txt (one relative path per line).
# The trainer itself is one file: BepInEx\plugins\EtGTrainer.dll. No game file is edited.
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName   = "EtG.exe"
$DataDir   = "EtG_Data"
$PluginRel = "BepInEx\plugins\EtGTrainer.dll"
$OwnManifestName  = "EtGTrainer_install_manifest.txt"
$CoreManifestName = "EtG_core_manifest.txt"
# Game version 2.1.9 (Epic build, Unity 2017.4.27f1). Any other build is refused.
$KnownExe = "220E76C1263559BB38DA6C1ED8B0F473F2FF67E5234A6CCC93ECAB98725B5B61"
$KnownDll = "C6C0ECA9747651BBE3EEACEAB5E9F391C89E2A7DFB22A0D20F7034A42A9845C3"   # EtG_Data\Managed\Assembly-CSharp.dll

function Test-GameDir([string]$p) {
  return ($p -and (Test-Path (Join-Path $p $ExeName)) -and (Test-Path (Join-Path $p "$DataDir\Managed\Assembly-CSharp.dll")))
}
function Find-Game {
  # 1) Epic Games Launcher manifests
  $mdir = Join-Path $env:ProgramData "Epic\EpicGamesLauncher\Data\Manifests"
  if (Test-Path $mdir) {
    foreach ($f in Get-ChildItem $mdir -Filter *.item -ErrorAction SilentlyContinue) {
      try {
        $j = Get-Content $f.FullName -Raw | ConvertFrom-Json
        if ($j.InstallLocation -and (($j.LaunchExecutable -eq $ExeName) -or ($j.DisplayName -like "Enter the Gungeon*") -or (Test-GameDir $j.InstallLocation))) {
          if (Test-GameDir $j.InstallLocation) { return $j.InstallLocation }
        }
      } catch {}
    }
  }
  # 2) common folders on every fixed drive (also one level below, because Epic adds a suffix to some folder names)
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("EpicGames","Epic Games","Program Files\Epic Games","Program Files (x86)\Epic Games","Games","Games\Epic Games")) {
      $base = Join-Path $d.Root $rel
      if (-not (Test-Path $base)) { continue }
      foreach ($c in @($base) + @(Get-ChildItem $base -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })) {
        if (Test-GameDir $c) { return $c }
        foreach ($leaf in @("EnterTheGungeon","Enter the Gungeon")) { $p = Join-Path $c $leaf; if (Test-GameDir $p) { return $p } }
      }
    }
  }
  return ""
}

if (-not $GameDir) { $GameDir = Find-Game }
if (-not $GameDir) { $GameDir = Read-Host "Game folder not found automatically. Drag the folder that contains '$ExeName' into this window and press Enter" }
$GameDir = $GameDir.Trim().Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$ExeName' / '$DataDir\Managed\Assembly-CSharp.dll' not found in '$GameDir'." }
if (Get-Process -Name "EtG" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) { throw "Close the game first, then run the installer again." }

# refuse another game version
$hExe = (Get-FileHash (Join-Path $GameDir $ExeName) -Algorithm SHA256).Hash
$hDll = (Get-FileHash (Join-Path $GameDir "$DataDir\Managed\Assembly-CSharp.dll") -Algorithm SHA256).Hash
if ($hExe -ne $KnownExe -or $hDll -ne $KnownDll) {
  throw "This is not Enter the Gungeon 2.1.9 (Epic build) - the trainer was built for that version only. EtG.exe SHA-256 is $hExe. Nothing was changed."
}

$payload = Join-Path $PSScriptRoot "payload"
if (-not (Test-Path (Join-Path $payload $PluginRel))) { throw "payload\$PluginRel is missing - the pack is incomplete." }
$ownManifest  = Join-Path $GameDir $OwnManifestName
$coreManifest = Join-Path $GameDir $CoreManifestName

# ---- shared core: install only what is missing ----
$haveLoader = (Test-Path (Join-Path $GameDir "BepInEx\core\BepInEx.dll")) -and (Test-Path (Join-Path $GameDir "winhttp.dll"))
if ($haveLoader) {
  Write-Host "BepInEx core already present - keeping it, adding only the trainer plugin."
} else {
  Write-Host "Installing the BepInEx core (what is missing only)..."
  $coreAdded = @()
  if (Test-Path $coreManifest) { $coreAdded = @(Get-Content $coreManifest) }
  foreach ($f in Get-ChildItem $payload -Recurse -File -Force) {
    $r = $f.FullName.Substring($payload.Length + 1)
    if ($r -eq $PluginRel) { continue }
    $dst = Join-Path $GameDir $r
    if (Test-Path $dst) { continue }                      # never replace an existing file (an existing doorstop_config.ini stays as it is)
    New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
    Copy-Item $f.FullName $dst -Force
    $coreAdded += $r
  }
  $coreAdded | Select-Object -Unique | Set-Content $coreManifest
}

# ---- the trainer plugin ----
$dstPlugin = Join-Path $GameDir $PluginRel
New-Item -ItemType Directory -Force (Split-Path $dstPlugin) | Out-Null
Copy-Item (Join-Path $payload $PluginRel) $dstPlugin -Force
@($PluginRel) | Set-Content $ownManifest

Write-Host ""
Write-Host "Installed Enter the Gungeon Offline Trainer into $GameDir"
Write-Host "Start the game as usual. In-game keys:"
Write-Host "  F1 God mode  F2 +500 casings  F3 Unlimited casings/keys/blanks/ammo  F4 Unlimited dodge-roll chain (the game's jump)"
Write-Host "  F5 Speed x2  F6 Reveal map  F7 Heal hearts + armor  F8 Hide/show menu  F9 One-hit kill  F10 +100 Hegemony Credits (permanent)"
Write-Host "Single-player only. Stats and credits you earn are saved in your save file."
Write-Host "Undo: run Uninstall.bat."
