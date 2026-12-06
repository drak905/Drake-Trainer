# Installs the FRAMED Collection offline native trainer (bin\version.dll proxy + MinHook + Dear ImGui).
# Safe to re-run. Never modifies any original game file.
# Usage: Install.ps1 [-GameDir "E:\GOGGalaxy\FRAMED Collection"] [-Quiet]
param([string]$GameDir = "", [switch]$Quiet)
$ErrorActionPreference = "Stop"

$ExeRel   = "bin\Framed.exe"
$SdlRel   = "bin\SDL2.dll"
$ProxyRel = "bin\version.dll"
$GogId    = "1974250642"
$ManifestName = "FramedTrainer_install_manifest.txt"

# GOG / Build 59864470185306663 (TimeDateStamp 0x5B483FE0, x86 native MSVC 2013 + SDL2). Refuses other builds.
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
# Allow user to drop either root "FRAMED Collection" or "FRAMED Collection\bin"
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

$srcProxy = Join-Path (Join-Path $PSScriptRoot "payload") $ProxyRel
if (-not (Test-Path $srcProxy)) { throw "payload\$ProxyRel is missing - package is incomplete." }

$dstProxy = Join-Path $GameDir $ProxyRel
Copy-Item -Path $srcProxy -Destination $dstProxy -Force
@($ProxyRel) | Set-Content -Path (Join-Path $GameDir $ManifestName) -Encoding UTF8

Write-Host ""
Write-Host "Installed FRAMED Collection Offline Trainer into $GameDir"
Write-Host "Start the game normally. Press F11/Insert to toggle menu, F12 for EN/VI."
Write-Host "Undo: close the game and run Uninstall.bat."
