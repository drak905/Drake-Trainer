# Shared helpers for Install / Uninstall of the Space Grunts trainer pack.
# config.json is edited by config-merge.ps1 (same file as in the Vietnamese pack): parse and write, no text replace.
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'config-merge.ps1')

$script:GameDatSha256 = 'BF9FFDD25DD9EA58F29247BF7A48C0BE6CCEC513344C9623EB6CE2C506074016'
$script:GogKey        = 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1538951699'
$script:TrainerDir    = 'SpaceGruntsTrainer'
$script:ManifestName  = 'SpaceGrunts_Trainer_install_manifest.txt'

function Find-GameDir([string]$Given) {
    if ($Given) {
        $d = $Given.Trim('"').TrimEnd('\')
        if (Test-Path -LiteralPath (Join-Path $d 'spacegrunts.dat')) { return (Resolve-Path -LiteralPath $d).Path }
        throw "spacegrunts.dat was not found in '$d'. Drag the Space Grunts game folder onto Install.bat."
    }
    try {
        $p = (Get-ItemProperty -Path $script:GogKey -ErrorAction Stop).path
        if ($p -and (Test-Path -LiteralPath (Join-Path $p 'spacegrunts.dat'))) { return (Resolve-Path -LiteralPath $p).Path }
    } catch { }
    throw "Could not find the GOG install of Space Grunts (registry key not found). Drag the game folder onto Install.bat."
}

function Assert-GameBuild([string]$Dir) {
    $h = (Get-FileHash -LiteralPath (Join-Path $Dir 'spacegrunts.dat') -Algorithm SHA256).Hash
    if ($h -ne $script:GameDatSha256) {
        throw "spacegrunts.dat has SHA-256 $h. This pack was made for $($script:GameDatSha256) (GOG build, v1.7.5). Nothing was changed."
    }
}

function Assert-GameNotRunning([string]$Dir) {
    $exe = (Join-Path $Dir 'spacegrunts.exe').ToLowerInvariant()
    $run = Get-Process -ErrorAction SilentlyContinue | Where-Object { try { $_.Path -and $_.Path.ToLowerInvariant() -eq $exe } catch { $false } }
    if ($run) { throw "Space Grunts is running from this folder (PID $($run[0].Id)). Close the game and run this again." }
}

function Sha([string]$Path) { if (Test-Path -LiteralPath $Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash } else { '(absent)' } }
