# Duck Paradox - Vietnamese language pack installer (BepInEx 5 + plugin). Safe to re-run.
# Usage: Install.ps1 [-GameDir "E:\GOGGalaxy\Duck Paradox"] [-Quiet]
#
# Shared BepInEx core rule (identical to the Trainer pack): the loader core is installed ONLY when missing.
#   core = winhttp.dll, doorstop_config.ini, .doorstop_version, BepInEx\core\
#   Files this pack adds to core are listed in DuckParadox_core_manifest.txt.
# Vietnamese plugin added: BepInEx\plugins\DuckParadoxVietnamese.dll + BepInEx\plugins\DuckParadoxVI\{vi.tsv, BeVietnamPro-Bold.ttf}.
# No original game file is modified.
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"
$ExeName   = "Duck Paradox.exe"
$DataDir   = "Duck Paradox_Data"
$GogId     = "1816031813"
$PluginRel = "BepInEx\plugins\DuckParadoxVietnamese.dll"
$DataRel   = "BepInEx\plugins\DuckParadoxVI"
$OwnManifestName  = "DuckParadoxVietnamese_install_manifest.txt"
$CoreManifestName = "DuckParadox_core_manifest.txt"
# GOG build 1.0.0.2 (buildId 57983711867172359, Unity 2021.1.12f1 Mono x64). Any other build is refused.
$KnownExe = "6521B27D46583A9BADF3CA9E1B0EB551CFE066E0ABDE08CAD8F5DD3FDC006E71"
$KnownDll = "4364441179337B26AC99CC9E2B770C5EF7882361976C2FCD66F5C024A0274CC7"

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
        $p = Join-Path $c "Duck Paradox"; if (Test-GameDir $p) { return $p }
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
if (Get-Process -Name "Duck Paradox" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) { throw "Close the game first, then run the installer again." }

$hExe = (Get-FileHash (Join-Path $GameDir $ExeName) -Algorithm SHA256).Hash
$hDll = (Get-FileHash (Join-Path $GameDir "$DataDir\Managed\Assembly-CSharp.dll") -Algorithm SHA256).Hash
if ($hExe -ne $KnownExe -or $hDll -ne $KnownDll) {
  throw "This is not the Duck Paradox GOG build (1.0.0.2 / buildId 57983711867172359) this pack was built for. Exe=$hExe Dll=$hDll. Nothing was changed."
}

$payload = Join-Path $PSScriptRoot "payload"
if (-not (Test-Path (Join-Path $payload $PluginRel)) -or
    -not (Test-Path (Join-Path $payload "$DataRel\vi.tsv")) -or
    -not (Test-Path (Join-Path $payload "$DataRel\BeVietnamPro-Bold.ttf"))) {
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
Write-Host "Installed Duck Paradox Vietnamese into $GameDir"
Write-Host "Start the game normally (GOG Galaxy or Duck Paradox.exe). Vietnamese is auto-selected on first launch (Options -> Language -> TIENG VIET)."
Write-Host "Undo: close the game and run Uninstall.bat."
