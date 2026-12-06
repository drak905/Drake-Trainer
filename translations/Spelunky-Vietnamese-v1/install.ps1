# Spelunky HD (GOG) Vietnamese pack v1 - installer (Windows PowerShell 5.1+)
# Vietnamese replaces the ITALIAN language slot (Language index 2). Changes only:
#   Spelunky.exe (48 bytes: UTF-8 reading for slot 2 only), Data\Localization\italian.pct,
#   Data\Textures\alltex.wad (3 font sheets appended at the end), alltex.wad.wix (3 lines), fontmain/fonthud/fontkid.fnt.
# Originals are kept as *.VANILLA next to the files. Never touches dinput8.dll or SpelunkyTrainer.*.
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

$pj = Join-Path $payload 'patch.json'
if (-not (Test-Path -LiteralPath $pj)) { Fail 'payload\patch.json is missing from the pack.' }
$P = Get-Content -LiteralPath $pj -Raw | ConvertFrom-Json

# 1. find the game folder: argument (dragged folder) -> GOG registry -> the folder above the pack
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
if (-not $game) { Fail 'Spelunky folder not found. Drag the game folder (the one with Spelunky.exe) onto Install.bat.' }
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
if ($running) { Fail ('Spelunky is running from this folder (PID ' + $running[0].Id + '). Close the game and run the installer again.') }

# 2. payload check against SHA256SUMS.txt
$sums = Join-Path $here 'SHA256SUMS.txt'
if (Test-Path -LiteralPath $sums) {
    foreach ($line in (Get-Content -LiteralPath $sums)) {
        if ($line -match '^([0-9A-Fa-f]{64})\s+\*?(payload[\\/].+)$') {
            $f = Join-Path $here ($Matches[2] -replace '/', '\')
            if (-not (Test-Path -LiteralPath $f)) { Fail ('Missing ' + $Matches[2]) }
            if ((Sha $f) -ne $Matches[1].ToUpper()) { Fail ('payload file does not match SHA256SUMS.txt (damaged download?): ' + $Matches[2]) }
        }
    }
}

# 3. state of every file: vanilla / ours / unknown
$state = @{}
$h = Sha $exe
if ($h -eq $P.vanilla.exe) { $state.exe = 'vanilla' } elseif ($h -eq $P.patched.exe) { $state.exe = 'ours' } else { Fail ('Unsupported Spelunky.exe (SHA-256 ' + $h + '). This pack needs the GOG build gog-9. Nothing was changed.') }
$h = Sha $wix
if ($h -eq $P.vanilla.wix) { $state.wix = 'vanilla' } elseif ($h -eq $P.patched.wix) { $state.wix = 'ours' } else { Fail 'alltex.wad.wix is not the GOG original. Nothing was changed.' }
$h = Sha $pct
if ($h -eq $P.vanilla.italian) { $state.pct = 'vanilla' } elseif ($h -eq $P.patched.italian) { $state.pct = 'ours' } else { Fail 'italian.pct is not the GOG original. Nothing was changed.' }
foreach ($n in $fnts) {
    $h = Sha (Join-Path $T ($n + '.fnt'))
    if ($h -eq $P.vanilla.$n) { $state[$n] = 'vanilla' } elseif ($h -eq $P.patched.$n) { $state[$n] = 'ours' } else { Fail ($n + '.fnt is not the GOG original. Nothing was changed.') }
}
$wl = (Get-Item -LiteralPath $wad).Length
$wadMode = ''
if ($wl -eq $P.wadFullLength) {
    if ((PrefixSha $wad $P.wadVanillaLength) -ne $P.vanilla.wad) { Fail 'alltex.wad is not the GOG original. Nothing was changed.' }
    $wadMode = 'ours'
} elseif ($wl -ge $P.wadVanillaLength) {
    if ((PrefixSha $wad $P.wadVanillaLength) -ne $P.vanilla.wad) { Fail 'alltex.wad is not the GOG original. Nothing was changed.' }
    $wadMode = 'cut'    # an interrupted earlier install left extra bytes: cut and append again
} else { Fail 'alltex.wad is shorter than the GOG original. Nothing was changed.' }

# 4. backups (kept as *.VANILLA; never overwritten)
function Keep($p) { if (-not (Test-Path -LiteralPath ($p + '.VANILLA'))) { Copy-Item -LiteralPath $p -Destination ($p + '.VANILLA') } }
if ($state.exe -eq 'vanilla') { Keep $exe }
if ($state.wix -eq 'vanilla') { Keep $wix }
if ($state.pct -eq 'vanilla') { Keep $pct }
foreach ($n in $fnts) { if ($state[$n] -eq 'vanilla') { Keep (Join-Path $T ($n + '.fnt')) } }

# 5. write: wad first (harmless alone), then fonts, wix, text, exe last
if ($wl -ne $P.wadFullLength) {
    $fs = [IO.File]::Open($wad, 'Open', 'ReadWrite')
    try {
        $fs.SetLength([long]$P.wadVanillaLength); [void]$fs.Seek(0, 'End')
        foreach ($f in $P.append) { $b = [IO.File]::ReadAllBytes((Join-Path $payload $f)); $fs.Write($b, 0, $b.Length) }
    } finally { $fs.Dispose() }
}
if ((Get-Item -LiteralPath $wad).Length -ne $P.wadFullLength) { Fail 'alltex.wad length is wrong after writing.' }
foreach ($n in $fnts) { Copy-Item -LiteralPath (Join-Path $payload ($n + '.fnt')) -Destination (Join-Path $T ($n + '.fnt')) -Force }
Copy-Item -LiteralPath (Join-Path $payload 'alltex.wad.wix') -Destination $wix -Force
Copy-Item -LiteralPath (Join-Path $payload 'italian.pct') -Destination $pct -Force
if ($state.exe -eq 'vanilla') {
    $bytes = [IO.File]::ReadAllBytes($exe)
    foreach ($e in $P.exe) {
        $old = [byte[]]($e.old -split '(?<=\G..)(?!$)' | ForEach-Object { [Convert]::ToByte($_, 16) })
        $new = [byte[]]($e.new -split '(?<=\G..)(?!$)' | ForEach-Object { [Convert]::ToByte($_, 16) })
        for ($i = 0; $i -lt $old.Length; $i++) { if ($bytes[$e.off + $i] -ne $old[$i]) { Fail ('Spelunky.exe differs at offset ' + $e.off + '. Nothing else was changed.') } }
        for ($i = 0; $i -lt $new.Length; $i++) { $bytes[$e.off + $i] = $new[$i] }
    }
    [IO.File]::WriteAllBytes($exe, $bytes)
}
# 6. verify
$bad = @()
if ((Sha $exe) -ne $P.patched.exe) { $bad += 'Spelunky.exe' }
if ((Sha $wix) -ne $P.patched.wix) { $bad += 'alltex.wad.wix' }
if ((Sha $pct) -ne $P.patched.italian) { $bad += 'italian.pct' }
foreach ($n in $fnts) { if ((Sha (Join-Path $T ($n + '.fnt'))) -ne $P.patched.$n) { $bad += ($n + '.fnt') } }
if ((PrefixSha $wad $P.wadFullLength) -ne $P.patched.wad) { $bad += 'alltex.wad' }
if ($bad.Count) { Fail ('Verification failed for: ' + ($bad -join ', ') + '. Run Uninstall.bat to go back.') }

$manifest = Join-Path $game 'SpelunkyVI_install_manifest.txt'
$enc = New-Object System.Text.UTF8Encoding($false)
[IO.File]::WriteAllLines($manifest, @(
    'Spelunky Vietnamese pack v1',
    ('installed: ' + (Get-Date -Format 's')),
    ('Spelunky.exe sha256: ' + (Sha $exe) + ' (vanilla ' + $P.vanilla.exe + ')'),
    ('alltex.wad length: ' + $wl + ' -> ' + $P.wadFullLength),
    ('alltex.wad.wix sha256: ' + (Sha $wix)),
    ('italian.pct sha256: ' + (Sha $pct))
), $enc)

Write-Host ''
Write-Host 'Done. Vietnamese replaces the Italian slot.' -ForegroundColor Green
Write-Host ('Start the game, open Settings and choose the language row ' + $P.howto)

