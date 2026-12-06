# Spelunky HD (GOG) trainer v1 - uninstaller. Removes only the trainer's own files; the game and the Vietnamese pack are not touched.
param([string]$GameDir = '')
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
function Fail($m) { Write-Host ''; Write-Host ('ERROR: ' + $m) -ForegroundColor Red; exit 1 }
function Sha($p) { (Get-FileHash -Algorithm SHA256 -LiteralPath $p).Hash.ToUpper() }
function Test-GameDir([string]$d) { return ($d -and (Test-Path -LiteralPath (Join-Path $d 'Spelunky.exe')) -and (Test-Path -LiteralPath (Join-Path $d 'Data'))) }
# is this dinput8.dll the Spelunky trainer? (hash of the pack's dll, or the trainer's settings-file name inside the file)
function Is-Ours([string]$p) {
  $mine = Join-Path $here 'dinput8.dll'
  if ((Test-Path -LiteralPath $mine) -and (Sha $p) -eq (Sha $mine)) { return $true }
  $s = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($p))
  return $s.Contains('SpelunkyTrainer.ini')
}
$cand = @()
if ($GameDir) { $cand += $GameDir.Trim('"').TrimEnd('\') }
else {
  foreach ($key in 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1207659257', 'HKLM:\SOFTWARE\GOG.com\Games\1207659257') {
    try { $p = (Get-ItemProperty -LiteralPath $key -ErrorAction Stop).path; if ($p) { $cand += $p } } catch { }
  }
  $cand += (Split-Path -Parent $here)
  foreach ($dr in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($b in @($dr.Root, (Join-Path $dr.Root 'GOG Games'), (Join-Path $dr.Root 'GOGGalaxy'), (Join-Path $dr.Root 'GOG Galaxy\Games'),
                     (Join-Path $dr.Root 'Games'), (Join-Path $dr.Root 'Program Files (x86)\GOG Galaxy\Games'))) {
      if (-not (Test-Path -LiteralPath $b)) { continue }
      foreach ($c in (Get-ChildItem -LiteralPath $b -Directory -ErrorAction SilentlyContinue | Where-Object { $_.Name -match 'Spelunky' })) { $cand += $c.FullName }
    }
  }
}
$game = $null
foreach ($c in $cand) { if ((Test-GameDir $c) -and (Test-Path -LiteralPath (Join-Path $c 'dinput8.dll'))) { $game = (Resolve-Path -LiteralPath $c).Path; break } }
if (-not $game) { foreach ($c in $cand) { if (Test-GameDir $c) { $game = (Resolve-Path -LiteralPath $c).Path; break } } }
if (-not $game) { Fail 'Spelunky folder not found. Drag the game folder onto Uninstall.bat.' }
Write-Host ('Game folder: ' + $game)
$exe = Join-Path $game 'Spelunky.exe'
$running = Get-Process -Name 'Spelunky' -ErrorAction SilentlyContinue | Where-Object { try { $_.Path -and $_.Path.ToLowerInvariant() -eq $exe.ToLowerInvariant() } catch { $false } }
if ($running) { Fail 'Close Spelunky first.' }

$target = Join-Path $game 'dinput8.dll'
$bak = Join-Path $game 'dinput8.dll.pre-trainer.bak'
if (Test-Path -LiteralPath $target) {
  if (Is-Ours $target) { Remove-Item -LiteralPath $target -Force; Write-Host 'Removed dinput8.dll' }
  else { Write-Warning 'dinput8.dll in the game folder is not this trainer. Leaving it alone.' }
}
if ((Test-Path -LiteralPath $bak) -and -not (Test-Path -LiteralPath $target)) { Move-Item -LiteralPath $bak -Destination $target; Write-Host 'Restored the previous dinput8.dll' }
foreach ($n in 'SpelunkyTrainer.ini', 'SpelunkyTrainer.log') {
  $p = Join-Path $game $n
  if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force; Write-Host ('Removed ' + $n) }
}
Write-Host 'Uninstalled. Spelunky.exe and Data\ were not touched.'
