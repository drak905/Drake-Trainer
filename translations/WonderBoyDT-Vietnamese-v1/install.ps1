# Wonder Boy: The Dragon's Trap - Vietnamese language pack installer (PowerShell 5.1+).  Offline / single-player use.
# The Vietnamese text replaces the Swedish slot (bin_pc\strings\lang_04_sv.csv) and two new font files are added to bin_pc\font.
# wb.exe is not touched. The original Swedish file is kept as lang_04_sv.csv.VANILLA.
# Usage:  powershell -ExecutionPolicy Bypass -File install.ps1 [-GameDir "F:\EpicGames\WonderBoyTheDragonsTFUa87"] [-Force]
param([string]$GameDir = "", [switch]$Force)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$pl   = Join-Path $here 'payload'
$csvName   = 'lang_04_sv.csv'
$fontFiles = @('DragonVietSans-Regular.ttf', 'DragonVietSans-SemiBold.ttf', 'DragonVietSans-OFL.txt')
foreach ($f in @($csvName) + $fontFiles) { if (-not (Test-Path (Join-Path $pl $f))) { throw "payload\$f not found next to install.ps1" } }

# Swedish file of the game build this pack was made from, and that build's wb.exe
$vanillaHash = '4AED025B3F8C625AEB3C4ED4DAC9D998C58D760D87927206E328CB0335DFCB08'
$knownExe    = '6A23CD37D27457AACB61217DDE3E5CC6CDDB8CEDF616EAA2DBA93FAA8FB59F94'

function Test-GameDir($d) {
  return ($d -and (Test-Path -LiteralPath (Join-Path $d 'exe64\wb.exe')) -and (Test-Path -LiteralPath (Join-Path $d 'bin_pc\strings\main.csv')))
}

# 1. find the game folder: WonderBoyTheDragonsT* with exe64\wb.exe and .egstore, in the usual Epic places on every drive
if (-not $GameDir) {
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($par in @('', 'EpicGames', 'Epic Games', 'Games', 'Program Files\Epic Games', 'Program Files (x86)\Epic Games')) {
      $base = Join-Path $d.Root $par
      if (-not (Test-Path -LiteralPath $base)) { continue }
      foreach ($c in (Get-ChildItem -LiteralPath $base -Directory -Filter 'WonderBoyTheDragonsT*' -ErrorAction SilentlyContinue)) {
        if ((Test-GameDir $c.FullName) -and (Test-Path -LiteralPath (Join-Path $c.FullName '.egstore'))) { $GameDir = $c.FullName; break }
      }
      if ($GameDir) { break }
    }
    if ($GameDir) { break }
  }
}
if (-not $GameDir) { $GameDir = Read-Host "Path of the Wonder Boy: The Dragon's Trap folder (the one containing 'exe64\wb.exe')" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'exe64\wb.exe' and 'bin_pc\strings\main.csv' not found in '$GameDir'." }
Write-Host "Game folder: $GameDir"

# 2. the game must be closed
if (Get-Process -Name 'wb' -ErrorAction SilentlyContinue) { throw "Close the game first (wb.exe is running; check Task Manager)." }

# 3. version note
$eh = (Get-FileHash -LiteralPath (Join-Path $GameDir 'exe64\wb.exe') -Algorithm SHA256).Hash
if ($eh -ne $knownExe) { Write-Warning "wb.exe is not the build this pack was made from (sha256 $eh). New texts of a newer build will be missing or shown in English." }

# 4. install
$strDir  = Join-Path $GameDir 'bin_pc\strings'
$fontDir = Join-Path $GameDir 'bin_pc\font'
if (-not (Test-Path -LiteralPath $fontDir)) { throw "bin_pc\font not found in the game folder. Use Epic 'Verify' to restore it, then run this installer again." }
$target = Join-Path $strDir $csvName
$bak    = Join-Path $strDir ($csvName + '.VANILLA')
if (-not (Test-Path -LiteralPath $target)) { throw "$csvName not found in bin_pc\strings. Use Epic 'Verify' to restore it, then run this installer again." }
$ours = (Get-FileHash (Join-Path $pl $csvName) -Algorithm SHA256).Hash
$cur  = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
if ($cur -ne $ours) {
  if ($cur -eq $vanillaHash) {
    Copy-Item -LiteralPath $target -Destination $bak -Force
    if ((Get-FileHash -LiteralPath $bak -Algorithm SHA256).Hash -ne $vanillaHash) { throw "Backup verification failed." }
    Write-Host "Original Swedish file saved as $csvName.VANILLA"
  } else {
    Write-Warning "$csvName is not the original Swedish file (sha256 $cur): the game was updated or the file was edited."
    if (-not $Force) { $a = Read-Host "Install anyway? (y/N)"; if ($a -notmatch '^[yY]') { Write-Host "Aborted."; exit 1 } }
    if (-not (Test-Path -LiteralPath $bak)) { Copy-Item -LiteralPath $target -Destination $bak; Write-Host "Current file saved as $csvName.VANILLA" }
  }
}
# fonts first, so the game never sees the Vietnamese text without them
foreach ($f in $fontFiles) {
  $src = Join-Path $pl $f; $dst = Join-Path $fontDir $f
  Copy-Item -LiteralPath $src -Destination $dst -Force
  if ((Get-FileHash -LiteralPath $dst -Algorithm SHA256).Hash -ne (Get-FileHash $src -Algorithm SHA256).Hash) { throw "Copy verification failed: $f" }
}
if ($cur -ne $ours) {
  Copy-Item -LiteralPath (Join-Path $pl $csvName) -Destination $target -Force
  if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $ours) { throw "Copy verification failed: $csvName" }
} else { Write-Host "Vietnamese text already installed (identical file); fonts re-checked." }
Write-Host ""
Write-Host "Installed. Start the game, open Options > Language and choose 'tiếng việt' (the last entry, after 'polski')."
Write-Host "Saves, the game exe and the trainer (winmm.dll) are not touched. After an Epic update or 'Verify', run Install.bat again."
