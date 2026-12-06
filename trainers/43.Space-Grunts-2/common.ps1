# Shared helpers for Install / Uninstall of the Space Grunts 2 trainer pack.
# config.json is edited by config-merge.ps1 (same file as in the Vietnamese pack): parse and write, no text replace.
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'config-merge.ps1')

$script:GameDatSha256 = '0E32B2492D543D182DC2FE06056333600A634E9D05FC95386FBCC5FEC0DCCB27'
$script:GogKey        = 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1682258648'
$script:TrainerDir    = 'SpaceGrunts2Trainer'
$script:ManifestName  = 'SpaceGrunts2_Trainer_install_manifest.txt'

function Find-GameDir([string]$Given) {
    if ($Given) {
        $d = $Given.Trim('"').TrimEnd('\')
        if (Test-Path -LiteralPath (Join-Path $d 'spacegrunts2.dat')) { return (Resolve-Path -LiteralPath $d).Path }
        throw "spacegrunts2.dat was not found in '$d'. Drag the Space Grunts 2 game folder onto Install.bat."
    }
    try {
        $p = (Get-ItemProperty -Path $script:GogKey -ErrorAction Stop).path
        if ($p -and (Test-Path -LiteralPath (Join-Path $p 'spacegrunts2.dat'))) { return (Resolve-Path -LiteralPath $p).Path }
    } catch { }
    throw "Could not find the GOG install of Space Grunts 2 (registry key not found). Drag the game folder onto Install.bat."
}

function Assert-GameBuild([string]$Dir) {
    $h = (Get-FileHash -LiteralPath (Join-Path $Dir 'spacegrunts2.dat') -Algorithm SHA256).Hash
    if ($h -ne $script:GameDatSha256) {
        throw "spacegrunts2.dat has SHA-256 $h. This pack was made for $($script:GameDatSha256) (GOG build, v2.0.1b). Nothing was changed."
    }
}

function Assert-GameNotRunning([string]$Dir) {
    $exe = (Join-Path $Dir 'spacegrunts2.exe').ToLowerInvariant()
    $run = Get-Process -ErrorAction SilentlyContinue | Where-Object { try { $_.Path -and $_.Path.ToLowerInvariant() -eq $exe } catch { $false } }
    if ($run) { throw "Space Grunts 2 is running from this folder (PID $($run[0].Id)). Close the game and run this again." }
}

function Sha([string]$Path) { if (Test-Path -LiteralPath $Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash } else { '(absent)' } }
