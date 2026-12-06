# Installs the FRAMED Collection Vietnamese UI pack (36 native mod textures under assets\mod\ui\).
# Safe to re-run. Never modifies any original game file; coexists cleanly with FramedCollection-Trainer-v1.
# Usage: Install.ps1 [-GameDir "E:\GOGGalaxy\FRAMED Collection"] [-Quiet]
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"

$ExeRel   = "bin\Framed.exe"
$SdlRel   = "bin\SDL2.dll"
$GogId    = "1974250642"
$ManifestName = "FramedVietnamese_install_manifest.txt"

$KnownExe = "DC2E48260293C057F6CBD375B39027AE9FBC3A413948627BDB819B0531738092"
$KnownSdl = "FA3C8E8ED970FB6392A83E680D8DC307739EF7B16068FC2448896303E8797ECB"

function Test-GameDir([string]$p) {
  return ($p -and (Test-Path (Join-Path $p $ExeRel)) -and (Test-Path (Join-Path $p $SdlRel)))
}

function Find-Game {
  foreach ($k in @(
    "HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\$GogId",
    "HKLM:\SOFTWARE\GOG.com\Games\$GogId",
    "HKCU:\SOFTWARE\GOG.com\Games\$GogId"
  )) {
    try {
      $p = (Get-ItemProperty $k -ErrorAction Stop).path
      if ($p -and (Test-GameDir $p)) { return $p }
    } catch {}
  }
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @(
      "GOGGalaxy",
      "GOG Galaxy\Games",
      "GOG Games",
      "GOG",
      "Program Files (x86)\GOG Galaxy\Games",
      "Program Files\GOG Galaxy\Games",
      "Program Files (x86)\Steam\steamapps\common",
      "SteamLibrary\steamapps\common",
      "Games",
      "Games\GOG Galaxy",
      "Games\GOG Games"
    )) {
      $base = Join-Path $d.Root $rel
      if (-not (Test-Path $base)) { continue }
      foreach ($c in @($base) + @(Get-ChildItem $base -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })) {
        if (Test-GameDir $c) { return $c }
        $p = Join-Path $c "FRAMED Collection"
        if (Test-GameDir $p) { return $p }
      }
    }
  }
  return ""
}

if (-not $GameDir) { $GameDir = Find-Game }
if (-not $GameDir -and -not $Quiet) {
  $GameDir = Read-Host "Game folder not found automatically. Drag the folder that contains 'bin\Framed.exe' here and press Enter"
}
if (-not $GameDir) { throw "Game folder not found automatically." }

$GameDir = $GameDir.Trim().Trim('"').TrimEnd('\')
if ((Split-Path $GameDir -Leaf) -ieq "bin" -and (Test-Path (Join-Path $GameDir "Framed.exe"))) {
  $parent = Split-Path $GameDir -Parent
  if (Test-GameDir $parent) { $GameDir = $parent }
}
if (-not (Test-GameDir $GameDir)) { throw "'$ExeRel' and '$SdlRel' not found in '$GameDir'." }

if (Get-Process -Name "Framed" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) {
  throw "Close FRAMED Collection first, then run Install.bat again."
}

$hExe = (Get-FileHash (Join-Path $GameDir $ExeRel) -Algorithm SHA256).Hash.ToUpperInvariant()
$hSdl = (Get-FileHash (Join-Path $GameDir $SdlRel) -Algorithm SHA256).Hash.ToUpperInvariant()
if ($hExe -ne $KnownExe -or $hSdl -ne $KnownSdl) {
  throw "Unexpected build SHA-256 lock mismatch (Exe=$hExe, Sdl=$hSdl). Expected GOG FRAMED Collection build. Nothing was changed."
}

$payload = Join-Path $PSScriptRoot "payload"
$modSrc = Join-Path $payload "assets\mod\ui"
if (-not (Test-Path $modSrc)) { throw "payload\assets\mod\ui is missing - package is incomplete." }

$added = @()
foreach ($f in Get-ChildItem $modSrc -Recurse -File) {
  $rel = $f.FullName.Substring($payload.Length + 1)
  $dst = Join-Path $GameDir $rel
  New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
  Copy-Item -Path $f.FullName -Destination $dst -Force
  $added += $rel
}
$added | Set-Content -Path (Join-Path $GameDir $ManifestName) -Encoding UTF8

Write-Host ""
Write-Host "Installed FRAMED Collection Vietnamese UI Pack ($($added.Count) files) into $GameDir"
Write-Host "Launch the game normally - native Win32File::ResolveFilePath loads assets\mod\ automatically."
Write-Host "Undo: close the game and run Uninstall.bat."
