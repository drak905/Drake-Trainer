# Wonder Boy: The Dragon's Trap - Vietnamese language pack uninstaller.
# Usage: powershell -ExecutionPolicy Bypass -File uninstall.ps1 [-GameDir "..."]
param([string]$GameDir = "")
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$pl   = Join-Path $here 'payload'
$csvName   = 'lang_04_sv.csv'
$fontFiles = @('DragonVietSans-Regular.ttf', 'DragonVietSans-SemiBold.ttf', 'DragonVietSans-OFL.txt')
$ours = (Get-FileHash (Join-Path $pl $csvName) -Algorithm SHA256).Hash

function Test-GameDir($d) {
  return ($d -and (Test-Path -LiteralPath (Join-Path $d 'exe64\wb.exe')) -and (Test-Path -LiteralPath (Join-Path $d 'bin_pc\strings\main.csv')))
}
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
if (-not $GameDir) { $GameDir = Read-Host "Path of the Wonder Boy: The Dragon's Trap folder" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "'exe64\wb.exe' and 'bin_pc\strings\main.csv' not found in '$GameDir'." }
if (Get-Process -Name 'wb' -ErrorAction SilentlyContinue) { throw "Close the game first." }
Write-Host "Game folder: $GameDir"

$strDir  = Join-Path $GameDir 'bin_pc\strings'
$fontDir = Join-Path $GameDir 'bin_pc\font'
$target = Join-Path $strDir $csvName
$bak    = Join-Path $strDir ($csvName + '.VANILLA')
if (-not (Test-Path -LiteralPath $target)) { throw "$csvName not found in bin_pc\strings. Use Epic 'Verify' to restore it." }
$cur = (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash
if ($cur -eq $ours) {
  if (-not (Test-Path -LiteralPath $bak)) { throw "$csvName.VANILLA is missing, so the original cannot be restored. Use Epic 'Verify' (Manage > Verify) to get the Swedish file back." }
  Copy-Item -LiteralPath $bak -Destination $target -Force
  Remove-Item -LiteralPath $bak -Force
  Write-Host "Restored the original Swedish file."
} else {
  Write-Warning "$csvName in the game folder is not this pack's file - left untouched."
  if (Test-Path -LiteralPath $bak) { Write-Host "(An original copy is still there: $csvName.VANILLA)" }
}
# remove only the font files that are this pack's files
foreach ($f in $fontFiles) {
  $dst = Join-Path $fontDir $f
  if ((Test-Path -LiteralPath $dst) -and ((Get-FileHash -LiteralPath $dst -Algorithm SHA256).Hash -eq (Get-FileHash (Join-Path $pl $f) -Algorithm SHA256).Hash)) { Remove-Item -LiteralPath $dst -Force }
}
Write-Host "Done. Saves, the game exe and the trainer were never touched. If the game was set to 'tiếng việt', pick another language in Options > Language."
