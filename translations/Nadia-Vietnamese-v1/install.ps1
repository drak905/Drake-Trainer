# Treasure of Nadia Vietnamese pack v1 - installer (Windows PowerShell 5.1+)
# Adds the plugin DrakeVI.js and its text tables, points the game font (GameFont) to the shipped M+ font,
# and adds one line to www\js\plugins.js (shared with the Trainer pack, see plugins-merge.ps1).
# No game data file is edited. Uninstall.bat reverts everything.
param(
    [string]$GameDir = ''
)
$ErrorActionPreference = 'Stop'
$GogId = '1592693763'
$Title = 'Treasure of Nadia'
$KnownVersion = '25067903'
$FontFile = 'mplus-1m-regular.ttf'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$payload = Join-Path $here 'payload'

function Fail($m) { Write-Host ''; Write-Host ('ERROR: ' + $m) -ForegroundColor Red; exit 1 }
function Sha($p) { (Get-FileHash -Algorithm SHA256 -LiteralPath $p).Hash.ToUpper() }

. (Join-Path $here 'plugins-merge.ps1')
$ErrorActionPreference = 'Stop'

# 1. find the game folder: argument (dragged folder) -> GOG registry -> the folder above the pack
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
if (-not $game) { Fail 'Treasure of Nadia folder not found. Drag the game folder (the one with Game.exe) onto Install.bat.' }
Write-Host ('Game folder: ' + $game)

# 2. is it the right game, and is it closed
$sys = Get-Content -LiteralPath (Join-Path $game 'www\data\System.json') -Raw -Encoding UTF8
if ($sys -notmatch '"gameTitle"\s*:\s*"Treasure of Nadia"') { Fail 'This folder is not Treasure of Nadia (gameTitle differs). Nothing was changed.' }
if ($sys -match '"versionId"\s*:\s*(\d+)') {
    if ($Matches[1] -ne $KnownVersion) { Write-Host ('Note: game versionId is ' + $Matches[1] + ', this pack was built for ' + $KnownVersion + '. Text that changed in the newer game stays English.') -ForegroundColor Yellow }
}
if (-not (Test-Path -LiteralPath (Join-Path $game 'www\js\rpg_core.js'))) { Fail 'www\js\rpg_core.js is missing. Nothing was changed.' }
try { Pl-AssertGameNotRunning $game } catch { Fail $_.Exception.Message }

# 3. payload check
$sums = Join-Path $here 'SHA256SUMS.txt'
if (-not (Test-Path -LiteralPath $sums)) { Fail 'SHA256SUMS.txt is missing from the pack.' }
$files = @(Get-ChildItem -LiteralPath $payload -Recurse -File)
if ($files.Count -eq 0) { Fail 'payload folder is empty.' }
$sumMap = @{}
foreach ($l in Get-Content -LiteralPath $sums) { if ($l -match '^([0-9A-Fa-f]{64})\s+\*?(.+?)\s*$') { $sumMap[$Matches[2].Replace('/', '\')] = $Matches[1].ToUpper() } }
foreach ($f in $files) {
    $rel = 'payload\' + $f.FullName.Substring($payload.Length + 1)
    if (-not $sumMap.ContainsKey($rel)) { Fail ($rel + ' is not listed in SHA256SUMS.txt.') }
    if ((Sha $f.FullName) -ne $sumMap[$rel]) { Fail ($rel + ' does not match SHA256SUMS.txt (damaged download?).') }
}

# 4. font css: GameFont must point to the M+ font that ships with the game
$fontDir = Join-Path $game 'www\fonts'
$css = Join-Path $fontDir 'gamefont.css'
$cssOrig = $css + '.orig'
if (-not (Test-Path -LiteralPath (Join-Path $fontDir $FontFile))) { Fail ('www\fonts\' + $FontFile + ' is missing from the game folder. Repair the game in GOG Galaxy and run this again.') }
if (-not (Test-Path -LiteralPath $css)) { Fail 'www\fonts\gamefont.css is missing.' }
$cssText = [IO.File]::ReadAllText($css)
$newCss = $null
if ($cssText.Contains($FontFile)) {
    $newCss = $cssText      # already ours
} elseif ($cssText.Contains('url("QarmicSans.ttf")')) {
    $newCss = $cssText.Replace('url("QarmicSans.ttf")', ('url("' + $FontFile + '")'))
} else { Fail 'www\fonts\gamefont.css has an unknown layout. Nothing was changed.' }

# 5. write: files first, then css, then plugins.js last (the game only loads the plugin when its line exists)
$enc = New-Object System.Text.UTF8Encoding($false)
foreach ($f in $files) {
    $rel = $f.FullName.Substring($payload.Length + 1)
    $dst = Join-Path $game $rel
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dst) | Out-Null
    Copy-Item -LiteralPath $f.FullName -Destination $dst -Force
    if ((Sha $dst) -ne (Sha $f.FullName)) { Fail ('Copy failed (hash differs): ' + $rel) }
}
# tables of a bigger pack from an earlier install must not stay when this pack does not carry them
foreach ($tn in 'vi_stage2.tsv', 'vi_stage3.tsv') {
    $dstT = Join-Path $game ('www\js\plugins\DrakeVI\' + $tn)
    if (Test-Path -LiteralPath (Join-Path $payload ('www\js\plugins\DrakeVI\' + $tn))) { Write-Host ('Table installed: ' + $tn) }
    elseif (Test-Path -LiteralPath $dstT) { Remove-Item -LiteralPath $dstT -Force; Write-Host ('Removed older table: ' + $tn) }
}
if (-not (Test-Path -LiteralPath $cssOrig)) { Copy-Item -LiteralPath $css -Destination $cssOrig }
[IO.File]::WriteAllText($css, $newCss, $enc)
try { $st = Pl-SetPack $game 'vi' $true } catch { Fail $_.Exception.Message }

$mf = Join-Path $game 'www\js\plugins\DrakeVI\install_manifest.txt'
$lines = @(
    'Treasure of Nadia Vietnamese pack v1',
    ('installed: ' + (Get-Date -Format 's')),
    ('plugins.js order: ' + $st.Order),
    ('gamefont.css sha256: ' + (Sha $css)),
    ('DrakeVI.js sha256: ' + (Sha (Join-Path $game 'www\js\plugins\DrakeVI.js')))
)
[IO.File]::WriteAllLines($mf, $lines, $enc)

Write-Host ''
Write-Host 'Done. Vietnamese is on. Start the game as usual.' -ForegroundColor Green
Write-Host ('plugins.js order: ' + $st.Order)
