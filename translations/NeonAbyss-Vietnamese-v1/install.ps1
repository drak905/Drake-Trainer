# Neon Abyss - Vietnamese language installer (BepInEx 5 + plugin). Safe to re-run.
# Usage: install.ps1 [-GameDir "D:\Games\NeonAbyss"]
#
# Shared BepInEx core (same rule as the trainer pack): the core is installed ONLY if it is missing.
#   core = winhttp.dll, doorstop_config.ini (dll_search_path_override = unstripped_corlib), .doorstop_version,
#          BepInEx\core\, unstripped_corlib\   (this game's own Unity/.NET libraries are stripped, BepInEx needs full ones)
# The Vietnamese language is a plugin folder: BepInEx\plugins\NeonAbyssVietnamese\ (dll + vi.txt). No game file is edited.
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName   = "NeonAbyss.exe"
$DataDir   = "NeonAbyss_Data"
$PluginDirRel = "BepInEx\plugins\NeonAbyssVietnamese"
$PluginFiles  = @("$PluginDirRel\NeonAbyssVietnamese.dll", "$PluginDirRel\vi.txt")
$OwnManifestName  = "NeonAbyssVietnamese_install_manifest.txt"
$CoreManifestName = "NeonAbyss_core_manifest.txt"
$OverrideLine = "dll_search_path_override = unstripped_corlib"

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
        if ($j.InstallLocation -and (($j.LaunchExecutable -eq $ExeName) -or ($j.DisplayName -like "Neon Abyss*") -or (Test-GameDir $j.InstallLocation))) {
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
        foreach ($leaf in @("NeonAbyss","Neon Abyss")) { $p = Join-Path $c $leaf; if (Test-GameDir $p) { return $p } }
      }
    }
  }
  return ""
}

if (-not $GameDir) { $GameDir = Find-Game }
if (-not $GameDir) { $GameDir = Read-Host "Game folder not found automatically. Drag the folder that contains '$ExeName' into this window and press Enter" }
$GameDir = $GameDir.Trim().Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'$ExeName' / '$DataDir\Managed\Assembly-CSharp.dll' not found in '$GameDir'." }
if (Get-Process -Name "NeonAbyss" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) { throw "Close the game first, then run the installer again." }
$up = Join-Path $GameDir "UnityPlayer.dll"
if (Test-Path $up) {
  $uv = (Get-Item $up).VersionInfo.FileVersion
  if ($uv -and -not $uv.StartsWith("2018.4")) { Write-Warning "UnityPlayer is $uv, this pack was made for Unity 2018.4.21 (Neon Abyss Epic build)." }
}

$payload = Join-Path $PSScriptRoot "payload"
foreach ($pf in $PluginFiles) { if (-not (Test-Path (Join-Path $payload $pf))) { throw "payload\$pf is missing - the pack is incomplete." } }
$ownManifest  = Join-Path $GameDir $OwnManifestName
$coreManifest = Join-Path $GameDir $CoreManifestName
$cfgPath = Join-Path $GameDir "doorstop_config.ini"

# ---- shared core: install only what is missing ----
$haveLoader = (Test-Path (Join-Path $GameDir "BepInEx\core\BepInEx.dll")) -and (Test-Path (Join-Path $GameDir "winhttp.dll"))
$haveCorlib = (Test-Path (Join-Path $GameDir "unstripped_corlib\mscorlib.dll"))
$cfgOk = $false
if (Test-Path $cfgPath) { $cfgOk = [bool](Select-String -Path $cfgPath -Pattern '^\s*dll_search_path_override\s*=\s*unstripped_corlib\s*$' -Quiet) }
$coreAdded = @()
if (Test-Path $coreManifest) { $coreAdded = @(Get-Content $coreManifest) }

if ($haveLoader -and $haveCorlib -and $cfgOk) {
  Write-Host "BepInEx core already present - keeping it, adding only the Vietnamese plugin."
} else {
  Write-Host "Installing the BepInEx core (what is missing only)..."
  foreach ($f in Get-ChildItem $payload -Recurse -File -Force) {
    $r = $f.FullName.Substring($payload.Length + 1)
    if ($r -like "$PluginDirRel\*") { continue }
    $dst = Join-Path $GameDir $r
    if ($r -eq "doorstop_config.ini") { continue }          # handled below
    if ((Test-Path $dst) -and ($r -like "BepInEx\core\*" -or $r -eq "winhttp.dll")) { continue }   # never replace an existing loader
    if ((Test-Path $dst) -and ($r -like "unstripped_corlib\*")) { continue }
    New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
    Copy-Item $f.FullName $dst -Force
    $coreAdded += $r
  }
  if (-not (Test-Path $cfgPath)) {
    Copy-Item (Join-Path $payload "doorstop_config.ini") $cfgPath -Force
    $coreAdded += "doorstop_config.ini"
  } elseif (-not $cfgOk) {
    if (-not (Test-Path "$cfgPath.orig")) { Copy-Item $cfgPath "$cfgPath.orig" -Force }
    $txt = Get-Content $cfgPath -Raw
    if ($txt -match '(?m)^\s*dll_search_path_override\s*=.*$') { $txt = [regex]::Replace($txt, '(?m)^\s*dll_search_path_override\s*=.*$', $OverrideLine) }
    else { $txt = $txt.TrimEnd() + "`r`n`r`n[UnityMono]`r`n" + $OverrideLine + "`r`n" }
    [IO.File]::WriteAllText($cfgPath, $txt, (New-Object Text.UTF8Encoding($false)))
    if ($coreAdded -notcontains "doorstop_config.ini") { $coreAdded += "doorstop_config.ini" }
  }
  $coreAdded | Select-Object -Unique | Set-Content $coreManifest
}

# ---- the Vietnamese plugin ----
New-Item -ItemType Directory -Force (Join-Path $GameDir $PluginDirRel) | Out-Null
foreach ($pf in $PluginFiles) { Copy-Item (Join-Path $payload $pf) (Join-Path $GameDir $pf) -Force }
$PluginFiles | Set-Content $ownManifest

Write-Host ""
Write-Host "Installed Neon Abyss Vietnamese into $GameDir"
Write-Host "Start the game from the Epic Games Launcher as usual."
Write-Host "Then: Options > Language > pick the last entry, TIENG VIET (with accents in game)."
Write-Host "Undo: run Uninstall.bat."
