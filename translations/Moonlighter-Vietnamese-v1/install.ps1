# Moonlighter - Vietnamese language installer (BepInEx 5 + plugin). Safe to re-run.
# Usage: install.ps1 [-GameDir "D:\GOG Games\Moonlighter"]
#
# Shared BepInEx core (same rule as the trainer pack): the core is installed ONLY if it is missing.
#   core = winhttp.dll, doorstop_config.ini (stock), .doorstop_version, BepInEx\core\
#   Files this pack adds as core are listed in Moonlighter_core_manifest.txt (one relative path per line).
# The Vietnamese language is: BepInEx\plugins\MoonlighterVietnamese.dll + BepInEx\plugins\MoonlighterVietnamese\vi.tsv.
# No game file is edited.
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName   = "Moonlighter.exe"
$DataDir   = "Moonlighter_Data"
$GogId     = "2147483047"
$PluginRel = "BepInEx\plugins\MoonlighterVietnamese.dll"
$DataRel   = "BepInEx\plugins\MoonlighterVietnamese"
$OwnManifestName  = "MoonlighterVietnamese_install_manifest.txt"
$CoreManifestName = "Moonlighter_core_manifest.txt"
# GOG build 1.14.37.14 (Unity 2019.2.7f2, Mono). Any other build is refused.
$KnownExe = "5F4832E220E928E7973155BAC2E08104C35EEB66FEB0D3EA2CF3827A590C6608"
$KnownDll = "3D58664CCE598369B61BB3E95CBD14A2CB159AD4EB840588558799F52C0E0883"   # Moonlighter_Data\Managed\Assembly-CSharp.dll

function Test-GameDir([string]$p) {
  return ($p -and (Test-Path (Join-Path $p $ExeName)) -and (Test-Path (Join-Path $p "$DataDir\Managed\Assembly-CSharp.dll")))
}
function Find-Game {
  # 1) GOG registry (GOG Galaxy and the offline installer both write it)
  foreach ($k in @("HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\$GogId", "HKLM:\SOFTWARE\GOG.com\Games\$GogId", "HKCU:\SOFTWARE\GOG.com\Games\$GogId")) {
    try { $p = (Get-ItemProperty $k -ErrorAction Stop).path; if ($p -and (Test-GameDir $p)) { return $p } } catch {}
  }
  # 2) common folders on every fixed drive (also one level below)
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("GOGGalaxy","GOG Galaxy\Games","GOG Games","GOG","Program Files (x86)\GOG Galaxy\Games","Program Files\GOG Galaxy\Games","Games","Games\GOG Galaxy","Games\GOG Games")) {
      $base = Join-Path $d.Root $rel
      if (-not (Test-Path $base)) { continue }
      foreach ($c in @($base) + @(Get-ChildItem $base -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })) {
        if (Test-GameDir $c) { return $c }
        $p = Join-Path $c "Moonlighter"; if (Test-GameDir $p) { return $p }
      }
    }
  }
  return ""
}

if (-not $GameDir) { $GameDir = Find-Game }
if (-not $GameDir) { $GameDir = Read-Host "Game folder not found automatically. Drag the folder that contains '$ExeName' into this window and press Enter" }
$GameDir = $GameDir.Trim().Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$ExeName' / '$DataDir\Managed\Assembly-CSharp.dll' not found in '$GameDir'." }
if (Get-Process -Name "Moonlighter" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) { throw "Close the game first, then run the installer again." }

# refuse another game build
$hExe = (Get-FileHash (Join-Path $GameDir $ExeName) -Algorithm SHA256).Hash
$hDll = (Get-FileHash (Join-Path $GameDir "$DataDir\Managed\Assembly-CSharp.dll") -Algorithm SHA256).Hash
if ($hExe -ne $KnownExe -or $hDll -ne $KnownDll) {
  throw "This is not the Moonlighter GOG build 1.14.37.14 this pack was made for. Assembly-CSharp.dll SHA-256 is $hDll. Nothing was changed."
}

$payload = Join-Path $PSScriptRoot "payload"
if (-not (Test-Path (Join-Path $payload $PluginRel)) -or -not (Test-Path (Join-Path $payload "$DataRel\vi.tsv"))) { throw "payload\$PluginRel or payload\$DataRel\vi.tsv is missing - the pack is incomplete." }
$ownManifest  = Join-Path $GameDir $OwnManifestName
$coreManifest = Join-Path $GameDir $CoreManifestName

# ---- shared core: install only what is missing, never replace an existing core file ----
$haveLoader = (Test-Path (Join-Path $GameDir "BepInEx\core\BepInEx.dll")) -and (Test-Path (Join-Path $GameDir "winhttp.dll"))
if ($haveLoader) {
  Write-Host "BepInEx core already present - keeping it, adding only the Vietnamese plugin."
} else {
  Write-Host "Installing the BepInEx core (what is missing only)..."
  $coreAdded = @()
  if (Test-Path $coreManifest) { $coreAdded = @(Get-Content $coreManifest) }
  foreach ($f in Get-ChildItem $payload -Recurse -File -Force) {
    $r = $f.FullName.Substring($payload.Length + 1)
    if ($r -eq $PluginRel -or $r -like "$DataRel\*") { continue }
    $dst = Join-Path $GameDir $r
    if (Test-Path $dst) { continue }                      # never replace an existing file (an existing doorstop_config.ini stays as it is)
    New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
    Copy-Item $f.FullName $dst -Force
    $coreAdded += $r
  }
  $coreAdded | Select-Object -Unique | Set-Content $coreManifest
}

# ---- the Vietnamese plugin ----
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
Write-Host "Installed Moonlighter Vietnamese into $GameDir"
Write-Host "Start the game as usual (GOG Galaxy or Moonlighter.exe)."
Write-Host "Then: Options > Game > Language > pick the last entry, Tieng Viet (with accents in game)."
Write-Host "Undo: run Uninstall.bat (it also sets the saved language back to English)."
