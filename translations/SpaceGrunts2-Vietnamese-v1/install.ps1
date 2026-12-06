# Space Grunts 2 Vietnamese pack v1 - installer (Windows PowerShell 5.1+)
# Puts SpaceGrunts2VI.jar at the FRONT of classPath in config.json. Never touches mainClass.
# Works together with the Space Grunts trainer pack in either install order (shared config-merge.ps1).
param(
    [string]$GameDir = ''
)
$ErrorActionPreference = 'Stop'
$ExpectedDatSha = '0E32B2492D543D182DC2FE06056333600A634E9D05FC95386FBCC5FEC0DCCB27'
$MyJar = 'SpaceGrunts2VI.jar'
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
    foreach ($key in 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1682258648', 'HKLM:\SOFTWARE\GOG.com\Games\1682258648') {
        try { $p = (Get-ItemProperty -LiteralPath $key -ErrorAction Stop).path; if ($p) { $candidates += $p } } catch { }
    }
    $candidates += (Split-Path -Parent $here)
}
$game = $null
foreach ($c in $candidates) {
    if ($c -and (Test-Path -LiteralPath (Join-Path $c 'spacegrunts2.exe')) -and (Test-Path -LiteralPath (Join-Path $c 'config.json'))) { $game = (Resolve-Path -LiteralPath $c).Path; break }
}
if (-not $game) { Fail 'Space Grunts 2 folder not found. Drag the game folder (the one with spacegrunts2.exe) onto Install.bat.' }
Write-Host ('Game folder: ' + $game)

# 2. supported build only
$dat = Join-Path $game 'spacegrunts2.dat'
if (-not (Test-Path -LiteralPath $dat)) { Fail 'spacegrunts2.dat not found in the game folder.' }
$datSha = Sha $dat
if ($datSha -ne $ExpectedDatSha) { Fail ('Unsupported game build. spacegrunts2.dat SHA-256 is ' + $datSha + ', this pack needs ' + $ExpectedDatSha + '. Nothing was changed.') }
$exeLow = (Join-Path $game 'spacegrunts2.exe').ToLowerInvariant()
$running = Get-Process -Name 'spacegrunts2' -ErrorAction SilentlyContinue | Where-Object { try { $_.Path -and $_.Path.ToLowerInvariant() -eq $exeLow } catch { $false } }
if ($running) { Fail ('Space Grunts 2 is running from this folder (PID ' + $running[0].Id + '). Close the game and run the installer again.') }

# 3. payload check
$src = Join-Path $payload $MyJar
if (-not (Test-Path -LiteralPath $src)) { Fail ('payload\' + $MyJar + ' is missing from the pack.') }
$sums = Join-Path $here 'SHA256SUMS.txt'
if (Test-Path -LiteralPath $sums) {
    $line = Get-Content -LiteralPath $sums | Where-Object { $_ -match 'payload[\\/]SpaceGrunts2VI\.jar\s*$' } | Select-Object -First 1
    if ($line) {
        $want = ($line -split '\s+')[0].ToUpper()
        if ((Sha $src) -ne $want) { Fail 'payload\SpaceGrunts2VI.jar does not match SHA256SUMS.txt (damaged download?).' }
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
if ((Sha $dst) -ne (Sha $src)) { Fail 'Copy of SpaceGrunts2VI.jar failed (hash differs).' }
try { $st = Sg-SetPack $game 'vi' $true } catch {
    if (-not $hadJar) { Remove-Item -LiteralPath $dst -Force -ErrorAction SilentlyContinue }
    Fail $_.Exception.Message
}
$cfgAfter = Sha $cfgPath

$manifest = Join-Path $game 'SpaceGrunts2VI_install_manifest.txt'
$enc = New-Object System.Text.UTF8Encoding($false)
$lines = @(
    'Space Grunts 2 Vietnamese pack v1',
    ('installed: ' + (Get-Date -Format 's')),
    ('spacegrunts2.dat sha256: ' + $datSha),
    ('SpaceGrunts2VI.jar sha256: ' + (Sha $dst)),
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
