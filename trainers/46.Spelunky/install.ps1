# Spelunky HD (GOG) trainer v1 - installer (Windows PowerShell 5.1+). Offline / single-player use only.
# Usage: Install.bat   or   powershell -ExecutionPolicy Bypass -File install.ps1 [-GameDir "D:\Games\Spelunky"]
# Adds only: dinput8.dll and SpelunkyTrainer.ini (the game later writes SpelunkyTrainer.log). Never edits Spelunky.exe or Data\.
# Works with the Vietnamese pack installed before or after (the trainer accepts both Spelunky.exe builds).
param([string]$GameDir = '')
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
function Fail($m) { Write-Host ''; Write-Host ('ERROR: ' + $m) -ForegroundColor Red; exit 1 }
function Sha($p) { (Get-FileHash -Algorithm SHA256 -LiteralPath $p).Hash.ToUpper() }

$dll = Join-Path $here 'dinput8.dll'
if (-not (Test-Path -LiteralPath $dll)) { Fail 'dinput8.dll not found next to install.ps1.' }
# the two Spelunky.exe builds this trainer is made for: GOG gog-9 as shipped, and the same exe patched by the Vietnamese pack
$known = @{ 'F2C2D4303826341E85C85232BB654413C774E79E22204597B048E92401CFBE29' = 'GOG gog-9 (original)';
            'BF97A3ED247221E84E47FEA4687502FA763E293C4A09E4978972DF5BCAEF8C69' = 'GOG gog-9 + Vietnamese pack v1' }
function Test-GameDir([string]$d) { return ($d -and (Test-Path -LiteralPath (Join-Path $d 'Spelunky.exe')) -and (Test-Path -LiteralPath (Join-Path $d 'Data'))) }

# 1. game folder: -GameDir, GOG registry, the folder above this pack, common folders on every drive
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
foreach ($c in $cand) { if (Test-GameDir $c) { $game = (Resolve-Path -LiteralPath $c).Path; break } }
if (-not $game) { Fail 'Spelunky folder not found. Drag the game folder (the one with Spelunky.exe) onto Install.bat.' }
Write-Host ('Game folder: ' + $game)
$exe = Join-Path $game 'Spelunky.exe'

# 2. the game must be closed
$exeLow = $exe.ToLowerInvariant()
$running = Get-Process -Name 'Spelunky' -ErrorAction SilentlyContinue | Where-Object { try { $_.Path -and $_.Path.ToLowerInvariant() -eq $exeLow } catch { $false } }
if ($running) { Fail ('Spelunky is running from this folder (PID ' + $running[0].Id + '). Close the game and run the installer again.') }

# 3. pack integrity and exact build check: another Spelunky.exe is refused, nothing is written
$sums = Join-Path $here 'SHA256SUMS.txt'
if (Test-Path -LiteralPath $sums) {
  foreach ($line in (Get-Content -LiteralPath $sums)) {
    if ($line -match '^([0-9A-Fa-f]{64})\s+\*?(dinput8\.dll)$') {
      if ((Sha $dll) -ne $Matches[1].ToUpper()) { Fail 'dinput8.dll does not match SHA256SUMS.txt (damaged download?).' }
    }
  }
}
$h = Sha $exe
if (-not $known.ContainsKey($h)) { Fail ('Unsupported Spelunky.exe (SHA-256 ' + $h + '). This trainer needs the GOG build gog-9, with or without the Vietnamese pack. Nothing was changed.') }
Write-Host ('Detected: Spelunky.exe ' + $known[$h])

# 4. dinput8.dll: keep a foreign one as dinput8.dll.pre-trainer.bak, then install and verify
$target = Join-Path $game 'dinput8.dll'
$bak = Join-Path $game 'dinput8.dll.pre-trainer.bak'
$ours = Sha $dll
if (Test-Path -LiteralPath $target) {
  $cur = Sha $target
  if ($cur -ne $ours) {
    if (-not (Test-Path -LiteralPath $bak)) { Copy-Item -LiteralPath $target -Destination $bak; Write-Host 'Existing dinput8.dll saved as dinput8.dll.pre-trainer.bak' }
    if ((Sha $bak) -ne $cur) { Fail 'Backup verification failed. Nothing was changed.' }
  }
}
Copy-Item -LiteralPath $dll -Destination $target -Force
if ((Sha $target) -ne $ours) { Fail 'Copy verification failed.' }

# 5. settings file: written only when absent (your edits are kept on re-install)
$ini = Join-Path $game 'SpelunkyTrainer.ini'
if (-not (Test-Path -LiteralPath $ini)) {
  $txt = @(
    '; Spelunky HD trainer settings. Key values are Windows virtual-key codes in decimal (F1=112 ... F12=123, A-Z = 65-90).',
    '; Delete this file to get the defaults back.',
    '[keys]', 'god=112', 'addmoney=113', 'jump=114', 'unlimited=115', 'speed=116', 'radar=117', 'refill=118', 'menu=120', 'language=122',
    '[trainer]', 'add_money=10000', '; jump_key = the key you use for Jump in the game (default Z = 90). Used by the unlimited-jump feature.', 'jump_key=90')
  Set-Content -LiteralPath $ini -Value $txt -Encoding ASCII
}
Write-Host ''
Write-Host 'Installed. Start Spelunky, choose Adventure mode (player 1) and press F9 for the trainer menu.'
Write-Host ('Log: ' + (Join-Path $game 'SpelunkyTrainer.log'))
Write-Host 'Undo: run Uninstall.bat.'
