# Spelunky HD (GOG) Vietnamese pack v1 - uninstaller. Brings Italian and every other changed file back.
param(
    [string]$GameDir = ''
)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$payload = Join-Path $here 'payload'

function Fail($m) { Write-Host ''; Write-Host ('ERROR: ' + $m) -ForegroundColor Red; exit 1 }
function Sha($p) { (Get-FileHash -Algorithm SHA256 -LiteralPath $p).Hash.ToUpper() }
function PrefixSha($p, [long]$n) {
    $fs = [IO.File]::OpenRead($p)
    try {
        $sha = [Security.Cryptography.SHA256]::Create(); $buf = New-Object byte[] 4MB; $left = $n
        while ($left -gt 0) {
            $r = $fs.Read($buf, 0, [int][Math]::Min($buf.Length, $left)); if ($r -le 0) { break }
            [void]$sha.TransformBlock($buf, 0, $r, $null, 0); $left -= $r
        }
        [void]$sha.TransformFinalBlock($buf, 0, 0)
        return ([BitConverter]::ToString($sha.Hash) -replace '-', '').ToUpper()
    } finally { $fs.Dispose() }
}
$P = Get-Content -LiteralPath (Join-Path $payload 'patch.json') -Raw | ConvertFrom-Json

$candidates = @()
if ($GameDir) {
    $candidates += $GameDir.Trim('"').TrimEnd('\')
} else {
    foreach ($key in 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1207659257', 'HKLM:\SOFTWARE\GOG.com\Games\1207659257') {
        try { $p = (Get-ItemProperty -LiteralPath $key -ErrorAction Stop).path; if ($p) { $candidates += $p } } catch { }
    }
    $candidates += (Split-Path -Parent $here)
}
$game = $null
foreach ($c in $candidates) {
    if ($c -and (Test-Path -LiteralPath (Join-Path $c 'Spelunky.exe')) -and (Test-Path -LiteralPath (Join-Path $c 'Data\Textures\alltex.wad'))) { $game = (Resolve-Path -LiteralPath $c).Path; break }
}
if (-not $game) { Fail 'Spelunky folder not found. Drag the game folder onto Uninstall.bat.' }
Write-Host ('Game folder: ' + $game)
$exe = Join-Path $game 'Spelunky.exe'
$T = Join-Path $game 'Data\Textures'
$L = Join-Path $game 'Data\Localization'
$wad = Join-Path $T 'alltex.wad'
$wix = Join-Path $T 'alltex.wad.wix'
$pct = Join-Path $L 'italian.pct'
$fnts = 'fontmain', 'fonthud', 'fontkid'
$exeLow = $exe.ToLowerInvariant()
$running = Get-Process -Name 'Spelunky' -ErrorAction SilentlyContinue | Where-Object { try { $_.Path -and $_.Path.ToLowerInvariant() -eq $exeLow } catch { $false } }
if ($running) { Fail ('Spelunky is running from this folder (PID ' + $running[0].Id + '). Close the game and run the uninstaller again.') }

$notes = @()
# restore one file: ours -> vanilla (from .VANILLA, hash-checked); vanilla -> nothing; other -> leave and say so
function Restore($path, $ours, $van, $label) {
    $h = Sha $path
    if ($h -eq $van) { return }
    if ($h -ne $ours) { $script:notes += ($label + ' is not the file this pack installed: left as it is.'); return }
    $bak = $path + '.VANILLA'
    if ((Test-Path -LiteralPath $bak) -and ((Sha $bak) -eq $van)) {
        Copy-Item -LiteralPath $bak -Destination $path -Force
        Remove-Item -LiteralPath $bak -Force
        Write-Host ('Restored ' + $label)
    } else { $script:notes += ('No valid ' + $label + '.VANILLA backup: ' + $label + ' left as it is.') }
}
# exe: from the backup, or by writing the original bytes back
$h = Sha $exe
if ($h -eq $P.patched.exe) {
    $bak = $exe + '.VANILLA'
    if ((Test-Path -LiteralPath $bak) -and ((Sha $bak) -eq $P.vanilla.exe)) {
        Copy-Item -LiteralPath $bak -Destination $exe -Force; Remove-Item -LiteralPath $bak -Force
    } else {
        $bytes = [IO.File]::ReadAllBytes($exe)
        foreach ($e in $P.exe) {
            $old = [byte[]]($e.old -split '(?<=\G..)(?!$)' | ForEach-Object { [Convert]::ToByte($_, 16) })
            for ($i = 0; $i -lt $old.Length; $i++) { $bytes[$e.off + $i] = $old[$i] }
        }
        [IO.File]::WriteAllBytes($exe, $bytes)
    }
    if ((Sha $exe) -ne $P.vanilla.exe) { Fail 'Spelunky.exe did not return to the original.' }
    Write-Host 'Restored Spelunky.exe'
} elseif ($h -eq $P.vanilla.exe) {
    if (Test-Path -LiteralPath ($exe + '.VANILLA')) { Remove-Item -LiteralPath ($exe + '.VANILLA') -Force }
} else { $notes += 'Spelunky.exe is not the file this pack installed (GOG repair or update?): left as it is.' }

Restore $pct $P.patched.italian $P.vanilla.italian 'italian.pct'
Restore $wix $P.patched.wix $P.vanilla.wix 'alltex.wad.wix'
foreach ($n in $fnts) { Restore (Join-Path $T ($n + '.fnt')) $P.patched.$n $P.vanilla.$n ($n + '.fnt') }
# wad last: only cut when the wix no longer points into the appended part
if ((Sha $wix) -eq $P.vanilla.wix) {
    $wl = (Get-Item -LiteralPath $wad).Length
    if ($wl -gt $P.wadVanillaLength) {
        if ((PrefixSha $wad $P.wadVanillaLength) -eq $P.vanilla.wad) {
            $fs = [IO.File]::Open($wad, 'Open', 'ReadWrite'); try { $fs.SetLength([long]$P.wadVanillaLength) } finally { $fs.Dispose() }
            Write-Host 'Restored alltex.wad (appended font sheets removed)'
        } else { $notes += 'alltex.wad is not the GOG original plus our sheets: left as it is.' }
    }
} else { $notes += 'alltex.wad.wix was not restored, so alltex.wad was left as it is.' }
$mf = Join-Path $game 'SpelunkyVI_install_manifest.txt'
if (Test-Path -LiteralPath $mf) { Remove-Item -LiteralPath $mf -Force }

Write-Host ''
foreach ($n in $notes) { Write-Host ('NOTE: ' + $n) -ForegroundColor Yellow }
if ($notes.Count) { Write-Host 'Uninstall finished with notes. Galaxy "Verify / Repair" can restore the rest.' -ForegroundColor Yellow }
else { Write-Host 'Done. Italian is back and the game is as the GOG original.' -ForegroundColor Green }
