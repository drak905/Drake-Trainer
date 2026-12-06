# Treasure of Nadia Vietnamese pack v1 - uninstaller. Removes only its own plugin line, files and font setting.
param(
    [string]$GameDir = ''
)
$ErrorActionPreference = 'Stop'
$GogId = '1592693763'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path

function Fail($m) { Write-Host ''; Write-Host ('ERROR: ' + $m) -ForegroundColor Red; exit 1 }
function Sha($p) { (Get-FileHash -Algorithm SHA256 -LiteralPath $p).Hash.ToUpper() }

. (Join-Path $here 'plugins-merge.ps1')
$ErrorActionPreference = 'Stop'

$candidates = @()
if ($GameDir) {
    $candidates += $GameDir.Trim('"').TrimEnd('\')
} else {
    foreach ($key in "HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\$GogId", "HKLM:\SOFTWARE\GOG.com\Games\$GogId") {
        try { $p = (Get-ItemProperty -LiteralPath $key -ErrorAction Stop).path; if ($p) { $candidates += $p } } catch { }
    }
    $candidates += (Split-Path -Parent $here)
}
$game = $null
foreach ($c in $candidates) {
    if ($c -and (Test-Path -LiteralPath (Join-Path $c 'Game.exe')) -and (Test-Path -LiteralPath (Join-Path $c 'www\data\System.json'))) { $game = (Resolve-Path -LiteralPath $c).Path; break }
}
if (-not $game) { Fail 'Treasure of Nadia folder not found. Drag the game folder onto Uninstall.bat.' }
Write-Host ('Game folder: ' + $game)
try { Pl-AssertGameNotRunning $game } catch { Fail $_.Exception.Message }

# plugins.js first (the game must never list a plugin whose file is gone)
try { $st = Pl-SetPack $game 'vi' $false } catch { Fail $_.Exception.Message }
Write-Host ('plugins.js order now: ' + $st.Order)

foreach ($f in 'www\js\plugins\DrakeVI.js') {
    $p = Join-Path $game $f
    if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force; Write-Host ('Deleted ' + $f) }
}
$d = Join-Path $game 'www\js\plugins\DrakeVI'
if (Test-Path -LiteralPath $d) { Remove-Item -LiteralPath $d -Recurse -Force; Write-Host 'Deleted www\js\plugins\DrakeVI\' }

$css = Join-Path $game 'www\fonts\gamefont.css'
$cssOrig = $css + '.orig'
if (Test-Path -LiteralPath $cssOrig) {
    Copy-Item -LiteralPath $cssOrig -Destination $css -Force
    if ((Sha $css) -eq (Sha $cssOrig)) { Remove-Item -LiteralPath $cssOrig -Force; Write-Host 'gamefont.css restored (byte-identical).' }
    else { Write-Host 'WARNING: gamefont.css restore did not verify; gamefont.css.orig was kept.' -ForegroundColor Yellow }
} else {
    Write-Host 'No gamefont.css.orig found: gamefont.css left as it is.'
}
Write-Host ''
Write-Host 'Done. The game is back to English only.' -ForegroundColor Green
