# Enter the Gungeon - Vietnamese language installer (BepInEx 5 + plugin). Safe to re-run.
# Usage: install.ps1 [-GameDir "D:\Games\EnterTheGungeon"]
#
# Shared BepInEx core (same rule as the trainer pack): installed ONLY if missing.
#   core = winhttp.dll, doorstop_config.ini, .doorstop_version, BepInEx\core\
# The Vietnamese language is a plugin folder BepInEx\plugins\EtGVietnamese\ (dll + text + font). No game file is edited.
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "EtG.exe"
$DataDir = "EtG_Data"
$PluginDirRel = "BepInEx\plugins\EtGVietnamese"
$OwnManifestName  = "EtGVietnamese_install_manifest.txt"
$CoreManifestName = "EtG_core_manifest.txt"
# The only game build this pack was made for (v2.1.9, Epic). Other builds are refused.
$KnownExe = @{ "220E76C1263559BB38DA6C1ED8B0F473F2FF67E5234A6CCC93ECAB98725B5B61" = "EtG.exe 2.1.9" }
$KnownAsm = @{ "C6C0ECA9747651BBE3EEACEAB5E9F391C89E2A7DFB22A0D20F7034A42A9845C3" = "Assembly-CSharp.dll 2.1.9" }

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
        if ($j.InstallLocation -and (Test-GameDir $j.InstallLocation)) { return $j.InstallLocation }
      } catch {}
    }
  }
  # 2) common folders on every drive (also one level below, because Epic adds a suffix to some folder names)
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

# refuse other game versions (by hash)
$hExe = (Get-FileHash (Join-Path $GameDir $ExeName) -Algorithm SHA256).Hash
$hAsm = (Get-FileHash (Join-Path $GameDir "$DataDir\Managed\Assembly-CSharp.dll") -Algorithm SHA256).Hash
if (-not $KnownExe.ContainsKey($hExe) -or -not $KnownAsm.ContainsKey($hAsm)) {
  throw "This is not the game build this pack was made for (Enter the Gungeon 2.1.9). EtG.exe SHA256 = $hExe. Nothing was changed."
}

$payload = Join-Path $PSScriptRoot "payload"
if (-not (Test-Path (Join-Path $payload "$PluginDirRel\EtGVietnamese.dll"))) { throw "payload\$PluginDirRel\EtGVietnamese.dll is missing - the pack is incomplete." }
$ownManifest  = Join-Path $GameDir $OwnManifestName
$coreManifest = Join-Path $GameDir $CoreManifestName

# ---- shared core: install only what is missing, never replace an existing core file ----
$haveCore = (Test-Path (Join-Path $GameDir "BepInEx\core\BepInEx.dll")) -and (Test-Path (Join-Path $GameDir "winhttp.dll"))
if ($haveCore) {
  Write-Host "BepInEx core already present - keeping it, adding only the Vietnamese plugin."
} else {
  Write-Host "Installing the BepInEx core (what is missing only)..."
  $coreAdded = @()
  if (Test-Path $coreManifest) { $coreAdded = @(Get-Content $coreManifest) }
  foreach ($f in Get-ChildItem $payload -Recurse -File -Force) {
    $r = $f.FullName.Substring($payload.Length + 1)
    if ($r -like "$PluginDirRel\*") { continue }
    $dst = Join-Path $GameDir $r
    if (Test-Path $dst) { continue }                      # never replace an existing file (doorstop_config.ini included)
    New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
    Copy-Item $f.FullName $dst -Force
    $coreAdded += $r
  }
  if ($coreAdded.Count -gt 0) { $coreAdded | Select-Object -Unique | Set-Content $coreManifest }
}

# ---- the Vietnamese plugin ----
$own = @()
New-Item -ItemType Directory -Force (Join-Path $GameDir $PluginDirRel) | Out-Null
foreach ($f in Get-ChildItem (Join-Path $payload $PluginDirRel) -Recurse -File) {
  $r = $f.FullName.Substring($payload.Length + 1)
  $dst = Join-Path $GameDir $r
  New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
  Copy-Item $f.FullName $dst -Force
  $own += $r
}
$own | Set-Content $ownManifest

Write-Host ""
Write-Host "Installed Enter the Gungeon Vietnamese into $GameDir"
Write-Host "Start the game as usual (Epic Games Launcher or EtG.exe)."
Write-Host "Then: Options > Gameplay > Language > pick the last entry, TIENG VIET (with accents in game)."
Write-Host "Undo: run Uninstall.bat (it also sets the saved language back to English)."
