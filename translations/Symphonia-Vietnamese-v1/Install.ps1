# Symphonia - Vietnamese language pack installer (BepInEx 5 + plugin). Safe to re-run.
# Usage: Install.ps1 [-GameDir "E:\GOGGalaxy\Symphonia"] [-Quiet]
#
# Shared BepInEx core rule (identical to the Trainer pack): the loader core is installed ONLY when missing.
#   core = winhttp.dll, doorstop_config.ini, .doorstop_version, BepInEx\core\
#   Files this pack adds to core are listed in Symphonia_core_manifest.txt.
# Vietnamese plugin added: BepInEx\plugins\SymphoniaVietnamese.dll + BepInEx\plugins\SymphoniaVI\{vi.tsv, UI_ControlsVI_XBox.png}.
# No original game file is modified.
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$ExeName   = "Symphonia.exe"
$DataDir   = "Symphonia_Data"
$GogId     = "2069516170"
$PluginRel = "BepInEx\plugins\SymphoniaVietnamese.dll"
$DataRel   = "BepInEx\plugins\SymphoniaVI"
$OwnManifestName  = "SymphoniaVietnamese_install_manifest.txt"
$CoreManifestName = "Symphonia_core_manifest.txt"
# GOG V1.0 (buildId 54533854502806685, Unity 2019.1.8 Mono x64). Any other build is refused.
$KnownExe = "2DEC7E7C07AA345776A7A3DDF0DBC5776B191045578F0A00D3928677EC546DD5"
$KnownDll = "ED4289742ED887E3436FC46003FEDBF0E8408BF6F42017198383803716CC21ED"

function Test-GameDir([string]$p) {
  return ($p -and (Test-Path (Join-Path $p $ExeName)) -and (Test-Path (Join-Path $p "$DataDir\Managed\Assembly-CSharp.dll")))
}
function Find-Game {
  foreach ($k in @("HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\$GogId", "HKLM:\SOFTWARE\GOG.com\Games\$GogId", "HKCU:\SOFTWARE\GOG.com\Games\$GogId")) {
    try { $p = (Get-ItemProperty $k -ErrorAction Stop).path; if ($p -and (Test-GameDir $p)) { return $p } } catch {}
  }
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("GOGGalaxy","GOG Galaxy\Games","GOG Games","GOG","Program Files (x86)\GOG Galaxy\Games","Program Files\GOG Galaxy\Games","Games","Games\GOG Galaxy","Games\GOG Games")) {
      $base = Join-Path $d.Root $rel
      if (-not (Test-Path $base)) { continue }
      foreach ($c in @($base) + @(Get-ChildItem $base -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })) {
        if (Test-GameDir $c) { return $c }
        $p = Join-Path $c "Symphonia"; if (Test-GameDir $p) { return $p }
      }
    }
  }
  return ""
}

if (-not $GameDir) { $GameDir = Find-Game }
if (-not $GameDir -and -not $Quiet) { $GameDir = Read-Host "Game folder not found automatically. Drag the folder that contains '$ExeName' into this window and press Enter" }
if (-not $GameDir) { throw "Game folder not found automatically." }
$GameDir = $GameDir.Trim().Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$ExeName' / '$DataDir\Managed\Assembly-CSharp.dll' not found in '$GameDir'." }
if (Get-Process -Name "Symphonia" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) { throw "Close the game first, then run the installer again." }

$hExe = (Get-FileHash (Join-Path $GameDir $ExeName) -Algorithm SHA256).Hash
$hDll = (Get-FileHash (Join-Path $GameDir "$DataDir\Managed\Assembly-CSharp.dll") -Algorithm SHA256).Hash
if ($hExe -ne $KnownExe -or $hDll -ne $KnownDll) {
  throw "This is not the Symphonia GOG build (V1.0 / buildId 54533854502806685) this pack was built for. Exe=$hExe Dll=$hDll. Nothing was changed."
}

$payload = Join-Path $PSScriptRoot "payload"
if (-not (Test-Path (Join-Path $payload $PluginRel)) -or
    -not (Test-Path (Join-Path $payload "$DataRel\vi.tsv")) -or
    -not (Test-Path (Join-Path $payload "$DataRel\UI_ControlsVI_XBox.png"))) {
  throw "payload\$PluginRel or $DataRel assets are missing - the pack is incomplete."
}
$ownManifest  = Join-Path $GameDir $OwnManifestName
$coreManifest = Join-Path $GameDir $CoreManifestName

# ---- shared core: install only what is missing, never replace an existing file ----
$haveLoader = (Test-Path (Join-Path $GameDir "BepInEx\core\BepInEx.dll")) -and (Test-Path (Join-Path $GameDir "winhttp.dll"))
if ($haveLoader) {
  Write-Host "BepInEx core already present - keeping it, adding only the Vietnamese plugin."
} else {
  Write-Host "Installing BepInEx core (missing files only)..."
  $coreAdded = @()
  if (Test-Path $coreManifest) { $coreAdded = @(Get-Content $coreManifest) }
  foreach ($f in Get-ChildItem $payload -Recurse -File -Force) {
    $r = $f.FullName.Substring($payload.Length + 1)
    if ($r -eq $PluginRel -or $r -like "$DataRel\*") { continue }
    $dst = Join-Path $GameDir $r
    if (Test-Path $dst) { continue }
    New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
    Copy-Item $f.FullName $dst -Force
    $coreAdded += $r
  }
  $coreAdded | Select-Object -Unique | Set-Content $coreManifest
}

# ---- Vietnamese plugin & data ----
$own = @()
New-Item -ItemType Directory -Force (Join-Path $GameDir $DataRel) | Out-Null
foreach ($f in @((Join-Path $payload $PluginRel)) + @(Get-ChildItem (Join-Path $payload $DataRel) -Recurse -File | ForEach-Object { $_.FullName })) {
  $r = $f.Substring($payload.Length + 1)
  $dst = Join-Path $GameDir $r
  New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
  Copy-Item $f $dst -Force
  $own += $r
}
$own | Set-Content $ownManifest

Write-Host ""
Write-Host "Installed Symphonia Vietnamese into $GameDir"
Write-Host "Start the game normally (GOG Galaxy or Symphonia.exe). Vietnamese is auto-selected on first launch (Settings -> Language -> Tieng Viet)."
Write-Host "Undo: close the game and run Uninstall.bat."
