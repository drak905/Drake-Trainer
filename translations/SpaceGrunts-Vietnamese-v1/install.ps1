# Space Grunts Vietnamese pack v1 - installer (Windows PowerShell 5.1+)
# Puts SpaceGruntsVI.jar at the FRONT of classPath in config.json. Never touches mainClass.
# Works together with the Space Grunts trainer pack in either install order (shared config-merge.ps1).
param(
    [string]$GameDir = ''
)
$ErrorActionPreference = 'Stop'
$ExpectedDatSha = 'BF9FFDD25DD9EA58F29247BF7A48C0BE6CCEC513344C9623EB6CE2C506074016'
$MyJar = 'SpaceGruntsVI.jar'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$payload = Join-Path $here 'payload'

function Fail($m) { Write-Host ''; Write-Host ('ERROR: ' + $m) -ForegroundColor Red; exit 1 }
function Sha($p) { (Get-FileHash -Algorithm SHA256 -LiteralPath $p).Hash.ToUpper() }

. (Join-Path $here 'config-merge.ps1')
$ErrorActionPreference = 'Stop'

# 1. find the game folder: argument (dragged folder) -> GOG registry -> the folder above the pack
$candidates = @()
if ($GameDir) {
    $candidates += $GameDir.Trim('"').TrimEnd('\')     # a dragged / given folder is the only candidate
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
if (-not $game) { Fail 'Space Grunts folder not found. Drag the game folder (the one with spacegrunts.exe) onto Install.bat.' }
Write-Host ('Game folder: ' + $game)

# 2. supported build only
$dat = Join-Path $game 'spacegrunts.dat'
if (-not (Test-Path -LiteralPath $dat)) { Fail 'spacegrunts.dat not found in the game folder.' }
$datSha = Sha $dat
if ($datSha -ne $ExpectedDatSha) { Fail ('Unsupported game build. spacegrunts.dat SHA-256 is ' + $datSha + ', this pack needs ' + $ExpectedDatSha + '. Nothing was changed.') }
$exeLow = (Join-Path $game 'spacegrunts.exe').ToLowerInvariant()
$running = Get-Process -Name 'spacegrunts' -ErrorAction SilentlyContinue | Where-Object { try { $_.Path -and $_.Path.ToLowerInvariant() -eq $exeLow } catch { $false } }
if ($running) { Fail ('Space Grunts is running from this folder (PID ' + $running[0].Id + '). Close the game and run the installer again.') }

# 3. payload check
$src = Join-Path $payload $MyJar
if (-not (Test-Path -LiteralPath $src)) { Fail ('payload\' + $MyJar + ' is missing from the pack.') }
$sums = Join-Path $here 'SHA256SUMS.txt'
if (Test-Path -LiteralPath $sums) {
    $line = Get-Content -LiteralPath $sums | Where-Object { $_ -match 'payload[\\/]SpaceGruntsVI\.jar\s*$' } | Select-Object -First 1
    if ($line) {
        $want = ($line -split '\s+')[0].ToUpper()
        if ((Sha $src) -ne $want) { Fail 'payload\SpaceGruntsVI.jar does not match SHA256SUMS.txt (damaged download?).' }
    }
}

# 4. config.json: validated and written by the shared routine (parse, no text replace, no BOM)
$cfgPath = Join-Path $game 'config.json'
try { [void](Sg-ReadConfig $game) } catch { Fail $_.Exception.Message }
$cfgBefore = Sha $cfgPath
$dst = Join-Path $game $MyJar
$hadJar = Test-Path -LiteralPath $dst
# copy the jar first (verify), then switch the config
Copy-Item -LiteralPath $src -Destination $dst -Force
if ((Sha $dst) -ne (Sha $src)) { Fail 'Copy of SpaceGruntsVI.jar failed (hash differs).' }
try { $st = Sg-SetPack $game 'vi' $true } catch {
    if (-not $hadJar) { Remove-Item -LiteralPath $dst -Force -ErrorAction SilentlyContinue }
    Fail $_.Exception.Message
}
$cfgAfter = Sha $cfgPath

$manifest = Join-Path $game 'SpaceGruntsVI_install_manifest.txt'
$enc = New-Object System.Text.UTF8Encoding($false)
$lines = @(
    'Space Grunts Vietnamese pack v1',
    ('installed: ' + (Get-Date -Format 's')),
    ('spacegrunts.dat sha256: ' + $datSha),
    ('SpaceGruntsVI.jar sha256: ' + (Sha $dst)),
    ('config.json before: ' + $cfgBefore),
    ('config.json after:  ' + $cfgAfter),
    ('classPath: ' + $st.ClassPath),
    ('mainClass: ' + $st.MainClass)
)
[IO.File]::WriteAllLines($manifest, $lines, $enc)

Write-Host ''
Write-Host 'Done. Vietnamese is on. Start the game as usual.' -ForegroundColor Green
Write-Host 'In the game press F11 to switch between Vietnamese and English.'
Write-Host ('classPath now: ' + $st.ClassPath)
