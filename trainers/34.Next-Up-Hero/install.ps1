# Next Up Hero - Offline Trainer installer (BepInEx 5 + plugin). Safe to re-run.
# Usage: install.ps1 [-GameDir "E:\EpicGames\NextUpHero"]   (the launcher folder or its "Game" subfolder both work)
#
# Shared BepInEx core (same rule as the Vietnamese pack): the core is installed ONLY if it is missing.
#   core = winhttp.dll, doorstop_config.ini (stock), .doorstop_version, BepInEx\core\
#   Files this pack adds are listed in NUH_core_manifest.txt (one relative path per line).
# The trainer itself is one file: BepInEx\plugins\NuhTrainer.dll. No game file is edited.
# All files go into the "Game" folder (the one with the Unity NextUpHero.exe and NextUpHero_Data).
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName   = "NextUpHero.exe"
$DataDir   = "NextUpHero_Data"
$PluginRel = "BepInEx\plugins\NuhTrainer.dll"
$OwnManifestName  = "NuhTrainer_install_manifest.txt"
$CoreManifestName = "NUH_core_manifest.txt"
# Game v1.0.5 (Epic build, Unity 2017.1.3f1). Any other build is refused.
$KnownExe = "E17D3871E0AF9E264544AD925F91297AED37461B98DFE4014BA207810B31F301"   # Game\NextUpHero.exe
$KnownDll = "E8339FBCE3ED075A871B3B6B7A7AB3100FAD4E4BDA72D821D9D4CC1909F332DB"   # Game\NextUpHero_Data\Managed\Assembly-CSharp.dll

# returns the folder that holds the Unity exe + data folder (p itself or p\Game), or ""
function Resolve-Game([string]$p) {
  if (-not $p) { return "" }
  foreach ($c in @((Join-Path $p "Game"), $p)) {
    if ((Test-Path (Join-Path $c $ExeName)) -and (Test-Path (Join-Path $c "$DataDir\Managed\Assembly-CSharp.dll"))) { return $c }
  }
  return ""
}
function Find-Game {
  $mdir = Join-Path $env:ProgramData "Epic\EpicGamesLauncher\Data\Manifests"
  if (Test-Path $mdir) {
    foreach ($f in Get-ChildItem $mdir -Filter *.item -ErrorAction SilentlyContinue) {
      try {
        $j = Get-Content $f.FullName -Raw | ConvertFrom-Json
        if ($j.InstallLocation) { $r = Resolve-Game $j.InstallLocation; if ($r -and (($j.DisplayName -like "Next Up Hero*") -or ($j.LaunchExecutable -eq $ExeName))) { return $r } }
      } catch {}
    }
  }
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("EpicGames","Epic Games","Program Files\Epic Games","Program Files (x86)\Epic Games","Games","Games\Epic Games")) {
      $base = Join-Path $d.Root $rel
      if (-not (Test-Path $base)) { continue }
      foreach ($c in @($base) + @(Get-ChildItem $base -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })) {
        $r = Resolve-Game $c; if ($r) { return $r }
        foreach ($leaf in @("NextUpHero","Next Up Hero")) { $r = Resolve-Game (Join-Path $c $leaf); if ($r) { return $r } }
      }
    }
  }
  return ""
}

if ($GameDir) { $GameDir = Resolve-Game ($GameDir.Trim().Trim('"').TrimEnd('\')) } else { $GameDir = Find-Game
  if (-not $GameDir) {
    $in = Read-Host "Game folder not found automatically. Drag the Next Up Hero folder (the one with the 'Game' folder inside) into this window and press Enter"
    if ($in) { $GameDir = Resolve-Game ($in.Trim().Trim('"').TrimEnd('\')) }
  }
}
if (-not $GameDir) { throw "Game\$ExeName / $DataDir\Managed\Assembly-CSharp.dll not found. Nothing was changed." }
if (Get-Process -Name "NextUpHero" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) { throw "Close the game first, then run the installer again." }

# refuse another game version
$hExe = (Get-FileHash (Join-Path $GameDir $ExeName) -Algorithm SHA256).Hash
$hDll = (Get-FileHash (Join-Path $GameDir "$DataDir\Managed\Assembly-CSharp.dll") -Algorithm SHA256).Hash
if ($hExe -ne $KnownExe -or $hDll -ne $KnownDll) {
  throw "This is not Next Up Hero 1.0.5 (Epic build) - the trainer was built for that version only. NextUpHero.exe SHA-256 is $hExe. Nothing was changed."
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
Write-Host "Installed Next Up Hero Offline Trainer into $GameDir"
Write-Host "Start the game as usual (the launcher or Game\NextUpHero.exe). On the title screen click START: the trainer goes offline."
Write-Host "  F1 God mode  F2 Heal  F3 Add tokens  F4 Unlimited tokens  F5 Unlimited dash (the game's nearest thing to a jump)"
Write-Host "  F6 Speed x2  F7 Pickup markers (the game has no map)  F8 Wide camera  F9 Menu  F10 One-hit kill  F11 Unlock all items  F12 Go offline"
Write-Host "Offline mode only. Tokens and items go into your local save and may sync to the server later - see README."
Write-Host "Undo: run Uninstall.bat."
