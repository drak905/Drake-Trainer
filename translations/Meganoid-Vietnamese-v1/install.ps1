# Meganoid Vietnamese pack v1 - installer (Windows PowerShell 5.1+)
# Adds MeganoidVI.jar at the FRONT of classPath in app\Meganoid.json. Never touches mainClass.
# Works together with the Meganoid trainer pack in either install order.
param(
    [string]$GameDir = ''
)
$ErrorActionPreference = 'Stop'
$ExpectedJarSha = '84D888AB56FA12A931707A514E5EAAABDC3F509BCDA5A4215F9993D1C8C75738'
$ExpectedExeSha = '108AC0A19812159E98D8132B44EB798E083423690D93763E2214E20C8D02337F'
$MyJar = 'MeganoidVI.jar'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$payload = Join-Path $here 'payload'

function Fail($m) { Write-Host ''; Write-Host ('ERROR: ' + $m) -ForegroundColor Red; exit 1 }
function Sha($p) { (Get-FileHash -Algorithm SHA256 -LiteralPath $p).Hash.ToUpper() }

# 1. find the game folder: argument (dragged folder) -> GOG registry -> common places
$candidates = @()
if ($GameDir) {
    $candidates += $GameDir.Trim('"').TrimEnd('\')     # a dragged / given folder is the only candidate
} else {
    foreach ($key in 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1438861093', 'HKLM:\SOFTWARE\GOG.com\Games\1438861093') {
        try { $p = (Get-ItemProperty -LiteralPath $key -ErrorAction Stop).path; if ($p) { $candidates += $p } } catch { }
    }
    $candidates += (Split-Path -Parent $here)
}
$game = $null
foreach ($c in $candidates) {
    if ($c -and (Test-Path -LiteralPath (Join-Path $c 'Meganoid.exe')) -and (Test-Path -LiteralPath (Join-Path $c 'app\Meganoid.json'))) { $game = (Resolve-Path -LiteralPath $c).Path; break }
}
if (-not $game) { Fail 'Meganoid folder not found. Drag the game folder (the one with Meganoid.exe) onto Install.bat.' }
Write-Host ('Game folder: ' + $game)

# 2. supported build only
$jar = Join-Path $game 'Meganoid.jar'
if (-not (Test-Path -LiteralPath $jar)) { Fail 'Meganoid.jar not found in the game folder.' }
$jarSha = Sha $jar
if ($jarSha -ne $ExpectedJarSha) { Fail ('Unsupported game build. Meganoid.jar SHA-256 is ' + $jarSha + ', this pack needs ' + $ExpectedJarSha + '. Nothing was changed.') }
$exeLow = (Join-Path $game 'Meganoid.exe').ToLowerInvariant()
$running = Get-Process -Name 'Meganoid' -ErrorAction SilentlyContinue | Where-Object { try { $_.Path -and $_.Path.ToLowerInvariant() -eq $exeLow } catch { $false } }
if ($running) { Fail ('Meganoid is running from this folder (PID ' + $running[0].Id + '). Close the game and run the installer again.') }

# 3. payload check
$src = Join-Path $payload $MyJar
if (-not (Test-Path -LiteralPath $src)) { Fail ('payload\' + $MyJar + ' is missing from the pack.') }
$sums = Join-Path $here 'SHA256SUMS.txt'
if (Test-Path -LiteralPath $sums) {
    $line = Get-Content -LiteralPath $sums | Where-Object { $_ -match 'payload[\\/]MeganoidVI\.jar\s*$' } | Select-Object -First 1
    if ($line) {
        $want = ($line -split '\s+')[0].ToUpper()
        if ((Sha $src) -ne $want) { Fail 'payload\MeganoidVI.jar does not match SHA256SUMS.txt (damaged download?).' }
    }
}

# 4. app\Meganoid.json: parse, edit only our entry, write without BOM
$jsonPath = Join-Path $game 'app\Meganoid.json'
$orig = Join-Path $game 'app\Meganoid.json.orig'
$jsonBefore = Sha $jsonPath
$raw = [IO.File]::ReadAllText($jsonPath)
try { $cfg = $raw | ConvertFrom-Json } catch { Fail 'app\Meganoid.json is not valid JSON. Nothing was changed.' }
if (-not $cfg.classPath) { Fail 'app\Meganoid.json has no classPath. Nothing was changed.' }
if (-not (Test-Path -LiteralPath $orig)) {
    Copy-Item -LiteralPath $jsonPath -Destination $orig
    Write-Host 'Backup: app\Meganoid.json.orig'
}
$cp = @($MyJar) + @($cfg.classPath | Where-Object { $_ -ne $MyJar })
$cfg.classPath = [string[]]$cp

# copy the jar first (verify), then switch the config
$dst = Join-Path $game $MyJar
Copy-Item -LiteralPath $src -Destination $dst -Force
if ((Sha $dst) -ne (Sha $src)) { Fail 'Copy of MeganoidVI.jar failed (hash differs).' }
$json = ConvertTo-Json -InputObject $cfg -Compress -Depth 5
$enc = New-Object System.Text.UTF8Encoding($false)
[IO.File]::WriteAllText($jsonPath, $json, $enc)
$check = [IO.File]::ReadAllText($jsonPath) | ConvertFrom-Json
if ($check.classPath[0] -ne $MyJar -or $check.mainClass -ne $cfg.mainClass) { Fail 'Config check failed after writing. Restore app\Meganoid.json from app\Meganoid.json.orig.' }
$jsonAfter = Sha $jsonPath

$manifest = Join-Path $game 'MeganoidVI_install_manifest.txt'
$lines = @(
    'Meganoid Vietnamese pack v1',
    ('installed: ' + (Get-Date -Format 's')),
    ('Meganoid.jar sha256: ' + $jarSha),
    ('MeganoidVI.jar sha256: ' + (Sha $dst)),
    ('app\Meganoid.json before: ' + $jsonBefore),
    ('app\Meganoid.json after:  ' + $jsonAfter),
    ('classPath: ' + ($check.classPath -join ' ; ')),
    ('mainClass: ' + $check.mainClass)
)
[IO.File]::WriteAllLines($manifest, $lines, $enc)

Write-Host ''
Write-Host 'Done. Vietnamese is on. Start the game as usual.' -ForegroundColor Green
Write-Host 'In the game press F11 to switch between Vietnamese and English.'
Write-Host ('classPath now: ' + ($check.classPath -join ', '))
