# Space Grunts Vietnamese pack v1 - uninstaller. Removes only its own entry and files.
param(
    [string]$GameDir = ''
)
$ErrorActionPreference = 'Stop'
$MyJar = 'SpaceGruntsVI.jar'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path

function Fail($m) { Write-Host ''; Write-Host ('ERROR: ' + $m) -ForegroundColor Red; exit 1 }

. (Join-Path $here 'config-merge.ps1')
$ErrorActionPreference = 'Stop'

$candidates = @()
if ($GameDir) {
    $candidates += $GameDir.Trim('"').TrimEnd('\')
} else {
    foreach ($key in 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1538951699', 'HKLM:\SOFTWARE\GOG.com\Games\1538951699') {
        try { $p = (Get-ItemProperty -LiteralPath $key -ErrorAction Stop).path; if ($p) { $candidates += $p } } catch { }
    }
    $candidates += (Split-Path -Parent $here)
}
$game = $null
foreach ($c in $candidates) {
    if ($c -and (Test-Path -LiteralPath (Join-Path $c 'spacegrunts.exe')) -and (Test-Path -LiteralPath (Join-Path $c 'config.json'))) { $game = (Resolve-Path -LiteralPath $c).Path; break }
}
if (-not $game) { Fail 'Space Grunts folder not found. Drag the game folder onto Uninstall.bat.' }
Write-Host ('Game folder: ' + $game)
$exeLow = (Join-Path $game 'spacegrunts.exe').ToLowerInvariant()
$running = Get-Process -Name 'spacegrunts' -ErrorAction SilentlyContinue | Where-Object { try { $_.Path -and $_.Path.ToLowerInvariant() -eq $exeLow } catch { $false } }
if ($running) { Fail ('Space Grunts is running from this folder (PID ' + $running[0].Id + '). Close the game and run the uninstaller again.') }

# config first (the game must never point to a missing jar), then the files
try { $st = Sg-SetPack $game 'vi' $false } catch { Fail $_.Exception.Message }
Write-Host ('classPath now: ' + $st.ClassPath + ' (mainClass untouched)')
foreach ($f in $MyJar, 'SpaceGruntsVI_install_manifest.txt') {
    $p = Join-Path $game $f
    if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force; Write-Host ('Deleted ' + $f) }
}
$d = Join-Path $game 'SpaceGruntsVI'
if (Test-Path -LiteralPath $d) { Remove-Item -LiteralPath $d -Recurse -Force }
$pref = Join-Path $env:USERPROFILE '.prefs\drake_spacegrunts_vi.properties'
if (Test-Path -LiteralPath $pref) { Remove-Item -LiteralPath $pref -Force }
if (Test-Path -LiteralPath (Join-Path $game 'config.json.orig')) {
    Write-Host 'Another mod (for example the trainer) is still installed: config.json.orig was kept.'
} else {
    Write-Host 'Config is back to the original.'
}
Write-Host ''
Write-Host 'Done. The game is back to English only.' -ForegroundColor Green
