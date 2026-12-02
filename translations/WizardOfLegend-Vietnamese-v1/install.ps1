# Wizard of Legend - Vietnamese language pack installer (BepInEx 5 plugin). Safe to re-run.
# Usage: double-click Install.bat   or   install.ps1 -GameDir "D:\EpicGames\WizardofLegend"
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "Wizard of Legend.exe"
$DataDir = "Wizard of Legend_Data"
$ManifestName = "WolVietnamese_install_manifest.txt"
$KnownAssemblySha256 = @("31128C4F6CFCEE330E16641DAEA465F49C86BA1FC39FF6FB0749C3D4E853E877",   # with the Backspace debug-menu patch
                         "19DDE25A3B0D2C11020AE8396C79903C472803E48FA9D055C015B2F46204E138")   # original Epic build

function Test-GameDir([string]$p) {
  return ($p -and (Test-Path -LiteralPath (Join-Path $p $ExeName)) -and (Test-Path -LiteralPath (Join-Path $p "$DataDir\Managed\Assembly-CSharp.dll")))
}
function Find-Game {
  # 1) Epic Games Launcher manifests
  foreach ($f in (Get-ChildItem "$env:ProgramData\Epic\EpicGamesLauncher\Data\Manifests\*.item" -ErrorAction SilentlyContinue)) {
    try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json; if ($j.LaunchExecutable -eq $ExeName -and (Test-GameDir $j.InstallLocation)) { return $j.InstallLocation } } catch {}
  }
  # 2) common folders on every fixed drive (Epic installs moved to another drive, Steam libraries)
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("EpicGames\WizardofLegend","Epic Games\WizardofLegend","Program Files\Epic Games\WizardofLegend","Games\WizardofLegend","SteamLibrary\steamapps\common\Wizard of Legend","Program Files (x86)\Steam\steamapps\common\Wizard of Legend")) {
      $c = Join-Path $d.Root $rel
      if (Test-GameDir $c) { return $c }
    }
  }
  return ""
}

if (-not $GameDir) { $GameDir = Find-Game }
if (-not $GameDir) { $GameDir = Read-Host "Game folder not found automatically. Paste the folder that contains '$ExeName'" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "$ExeName / $DataDir\Managed\Assembly-CSharp.dll not found in '$GameDir'." }
if (Get-Process ([IO.Path]::GetFileNameWithoutExtension($ExeName)) -ErrorAction SilentlyContinue) { throw "Close the game first, then run the installer again." }
if (-not (Test-Path -LiteralPath (Join-Path $GameDir "MonoBleedingEdge"))) { Write-Warning "No MonoBleedingEdge folder: this is not the Unity-Mono PC build this pack was made for." }
$sha = (Get-FileHash (Join-Path $GameDir "$DataDir\Managed\Assembly-CSharp.dll") -Algorithm SHA256).Hash
if ($sha -notin $KnownAssemblySha256) { Write-Warning "Game build differs from the tested one (Assembly-CSharp.dll sha256 $($sha.Substring(0,12))...). The plugin finds the game code by name, so it should still work; if the language is missing, see README." }
Write-Host "Game folder: $GameDir"

$manifest = Join-Path $GameDir $ManifestName
$rel = @()
$installedBepInEx = $false
if ((Test-Path -LiteralPath $manifest) -and ((Get-Content -LiteralPath $manifest) -contains "#BEPINEX_INSTALLED_BY_THIS_PACK")) {
  $installedBepInEx = $true
  $rel += (Get-Content -LiteralPath $manifest | Where-Object { $_ -and -not $_.StartsWith("#") -and (($_ -like "BepInEx\core\*") -or ($_ -in @("winhttp.dll","doorstop_config.ini",".doorstop_version"))) })
}

# --- 1) BepInEx (only when the game does not have it yet) ---------------------------------------------------------------
if (-not (Test-Path -LiteralPath (Join-Path $GameDir "BepInEx\core\BepInEx.dll"))) {
  $src = Join-Path $PSScriptRoot "payload\bepinex"
  foreach ($f in (Get-ChildItem -LiteralPath $src -Recurse -File -Force)) {
    $r = $f.FullName.Substring($src.Length + 1)
    $dst = Join-Path $GameDir $r
    New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
    if ((Test-Path -LiteralPath $dst) -and $r -in @("winhttp.dll","doorstop_config.ini") -and -not (Test-Path -LiteralPath "$dst.orig")) { Copy-Item -LiteralPath $dst "$dst.orig" -Force }
    Copy-Item -LiteralPath $f.FullName $dst -Force
    $rel += $r
  }
  $installedBepInEx = $true
  Write-Host "Installed BepInEx 5.4.23.3 (mod loader)."
} else { Write-Host "BepInEx already present - reusing it." }

# --- 2) the Vietnamese plugin -------------------------------------------------------------------------------------------
$src = Join-Path $PSScriptRoot "payload\plugin"
foreach ($f in (Get-ChildItem -LiteralPath $src -Recurse -File -Force)) {
  $r = $f.FullName.Substring($src.Length + 1)
  $dst = Join-Path $GameDir $r
  New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
  Copy-Item -LiteralPath $f.FullName $dst -Force
  $rel += $r
}
$lines = @()
if ($installedBepInEx) { $lines += "#BEPINEX_INSTALLED_BY_THIS_PACK" }
$lines += ($rel | Select-Object -Unique)
$lines | Set-Content -LiteralPath $manifest -Encoding ASCII

Write-Host ""
Write-Host "Installed the Vietnamese language pack into $GameDir"
Write-Host "Start the game, then choose:  Options > Language  and press Right once from English: 'Tieng Viet' is the 2nd entry."
