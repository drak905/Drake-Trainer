# Next Up Hero - Vietnamese language installer (BepInEx 5 + plugin). Safe to re-run.
# Usage: install.ps1 [-GameDir "E:\EpicGames\NextUpHero"]   (the folder that holds Game\NextUpHero.exe, or the Game folder itself)
#
# Shared BepInEx core (same rule as the trainer pack): installed ONLY if missing.
#   core = winhttp.dll, doorstop_config.ini, .doorstop_version, BepInEx\core\  (manifest NUH_core_manifest.txt)
# The Vietnamese language is the plugin BepInEx\plugins\NuhVietnamese.dll + data folder BepInEx\plugins\NuhVietnamese\
# (texts, Exo 2 font + license). No game file is edited.
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "NextUpHero.exe"
$DataDir = "NextUpHero_Data"
$OwnManifestName  = "NuhVietnamese_install_manifest.txt"
$CoreManifestName = "NUH_core_manifest.txt"
# The only game build this pack was made for (Next Up Hero 1.0.5, Epic). Other builds are refused.
$KnownExe = @{ "E17D3871E0AF9E264544AD925F91297AED37461B98DFE4014BA207810B31F301" = "NextUpHero.exe 1.0.5" }
$KnownAsm = @{ "E8339FBCE3ED075A871B3B6B7A7AB3100FAD4E4BDA72D821D9D4CC1909F332DB" = "Assembly-CSharp.dll 1.0.5" }

function Resolve-GameDir([string]$p) {
  if (-not $p) { return "" }
  foreach ($c in @($p, (Join-Path $p "Game"))) {
    if ((Test-Path (Join-Path $c $ExeName)) -and (Test-Path (Join-Path $c "$DataDir\Managed\Assembly-CSharp.dll"))) { return $c }
  }
  return ""
}
function Find-Game {
  $mdir = Join-Path $env:ProgramData "Epic\EpicGamesLauncher\Data\Manifests"
  if (Test-Path $mdir) {
    foreach ($f in Get-ChildItem $mdir -Filter *.item -ErrorAction SilentlyContinue) {
      try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json; $r = Resolve-GameDir $j.InstallLocation; if ($r) { return $r } } catch {}
    }
  }
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("EpicGames","Epic Games","Program Files\Epic Games","Program Files (x86)\Epic Games","Games","Games\Epic Games")) {
      $base = Join-Path $d.Root $rel
      if (-not (Test-Path $base)) { continue }
      foreach ($c in @($base) + @(Get-ChildItem $base -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })) {
        $r = Resolve-GameDir $c; if ($r) { return $r }
        foreach ($leaf in @("NextUpHero","Next Up Hero")) { $r = Resolve-GameDir (Join-Path $c $leaf); if ($r) { return $r } }
      }
    }
  }
  return ""
}

$GameDir = if ($GameDir) { Resolve-GameDir ($GameDir.Trim().Trim('"').TrimEnd('\')) } else { Find-Game }
if (-not $GameDir) {
  $in = Read-Host "Game folder not found automatically. Drag the folder that contains '$ExeName' (or its parent) into this window and press Enter"
  $GameDir = Resolve-GameDir ($in.Trim().Trim('"').TrimEnd('\'))
}
if (-not $GameDir) { throw "'$ExeName' / '$DataDir\Managed\Assembly-CSharp.dll' not found there." }
if (Get-Process -Name "NextUpHero" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) { throw "Close the game first, then run the installer again." }

# refuse other game versions (by hash)
$hExe = (Get-FileHash (Join-Path $GameDir $ExeName) -Algorithm SHA256).Hash
$hAsm = (Get-FileHash (Join-Path $GameDir "$DataDir\Managed\Assembly-CSharp.dll") -Algorithm SHA256).Hash
if (-not $KnownExe.ContainsKey($hExe) -or -not $KnownAsm.ContainsKey($hAsm)) {
  throw "This is not the game build this pack was made for (Next Up Hero 1.0.5). NextUpHero.exe SHA256 = $hExe. Nothing was changed."
}

$payload = Join-Path $PSScriptRoot "payload"
$PluginDll = "BepInEx\plugins\NuhVietnamese.dll"
$PluginDir = "BepInEx\plugins\NuhVietnamese"
if (-not (Test-Path (Join-Path $payload $PluginDll))) { throw "payload\$PluginDll is missing - the pack is incomplete." }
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
    if ($r -eq $PluginDll -or $r -like "$PluginDir\*") { continue }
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
foreach ($f in Get-ChildItem $payload -Recurse -File -Force) {
  $r = $f.FullName.Substring($payload.Length + 1)
  if (-not ($r -eq $PluginDll -or $r -like "$PluginDir\*")) { continue }
  $dst = Join-Path $GameDir $r
  New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
  Copy-Item $f.FullName $dst -Force
  $own += $r
}
$own | Set-Content $ownManifest

Write-Host ""
Write-Host "Installed Next Up Hero Vietnamese into $GameDir"
Write-Host "Start the game as usual (Epic Games Launcher). On the title screen: OPTIONS > LANGUAGE, press right (or left) until TIENG VIET shows, then confirm."
Write-Host "Undo: run Uninstall.bat (it also sets a saved Vietnamese language back to English)."
