# Meganoid Vietnamese pack v1 - uninstaller. Removes only its own entry and files.
param(
    [string]$GameDir = ''
)
$ErrorActionPreference = 'Stop'
$MyJar = 'MeganoidVI.jar'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path

function Fail($m) { Write-Host ''; Write-Host ('ERROR: ' + $m) -ForegroundColor Red; exit 1 }
function Sha($p) { (Get-FileHash -Algorithm SHA256 -LiteralPath $p).Hash.ToUpper() }

$candidates = @()
if ($GameDir) {
    $candidates += $GameDir.Trim('"').TrimEnd('\')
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
if (-not $game) { Fail 'Meganoid folder not found. Drag the game folder onto Uninstall.bat.' }
Write-Host ('Game folder: ' + $game)
$exeLow = (Join-Path $game 'Meganoid.exe').ToLowerInvariant()
$running = Get-Process -Name 'Meganoid' -ErrorAction SilentlyContinue | Where-Object { try { $_.Path -and $_.Path.ToLowerInvariant() -eq $exeLow } catch { $false } }
if ($running) { Fail ('Meganoid is running from this folder (PID ' + $running[0].Id + '). Close the game and run the uninstaller again.') }

$jsonPath = Join-Path $game 'app\Meganoid.json'
$orig = Join-Path $game 'app\Meganoid.json.orig'
$enc = New-Object System.Text.UTF8Encoding($false)
$cfg = [IO.File]::ReadAllText($jsonPath) | ConvertFrom-Json
if ($cfg.classPath -contains $MyJar) {
    $cfg.classPath = [string[]]@($cfg.classPath | Where-Object { $_ -ne $MyJar })
    [IO.File]::WriteAllText($jsonPath, (ConvertTo-Json -InputObject $cfg -Compress -Depth 5), $enc)
    Write-Host 'Removed MeganoidVI.jar from classPath (mainClass untouched).'
} else {
    Write-Host 'MeganoidVI.jar was not in classPath.'
}
foreach ($f in $MyJar, 'MeganoidVI_install_manifest.txt') {
    $p = Join-Path $game $f
    if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force; Write-Host ('Deleted ' + $f) }
}
$d = Join-Path $game 'MeganoidVI'
if (Test-Path -LiteralPath $d) { Remove-Item -LiteralPath $d -Recurse -Force }
$pref = Join-Path $env:USERPROFILE '.prefs\meganoid_vi.properties'
if (Test-Path -LiteralPath $pref) { Remove-Item -LiteralPath $pref -Force }

# if nothing else changed the config any more, the backup is no longer needed
if (Test-Path -LiteralPath $orig) {
    $o = [IO.File]::ReadAllText($orig) | ConvertFrom-Json
    $c = [IO.File]::ReadAllText($jsonPath) | ConvertFrom-Json
    if ((($o.classPath -join '|') -eq ($c.classPath -join '|')) -and ($o.mainClass -eq $c.mainClass)) {
        Copy-Item -LiteralPath $orig -Destination $jsonPath -Force
        Remove-Item -LiteralPath $orig -Force
        Write-Host 'Config is back to the original (backup file removed).'
    } else {
        Write-Host 'Another mod (for example the trainer) is still installed: app\Meganoid.json.orig was kept.'
    }
}
Write-Host ''
Write-Host 'Done. The game is back to English only.' -ForegroundColor Green
