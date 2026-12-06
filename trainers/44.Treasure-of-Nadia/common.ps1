# Shared helpers for Install / Uninstall of the Treasure of Nadia trainer pack.
# www\js\plugins.js is edited by plugins-merge.ps1 (same file as in the Vietnamese pack): line based, no JSON re-write.
$ErrorActionPreference = 'Stop'
. (Join-Path $PSScriptRoot 'plugins-merge.ps1')

$script:GameTitle    = 'Treasure of Nadia'
$script:VersionId    = '25067903'
$script:CoreSha256   = '9020B78D4984B61D58565FCC1D2F4D2071FD80F5FB3B83D4DE633B01E4AF7C5B'   # www\js\rpg_core.js of the GOG build
$script:GogKey       = 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1592693763'
$script:PluginFile   = 'DrakeTrainer.js'
$script:ExtraFiles   = @('DrakeTrainer.ini', 'DrakeTrainer.log')
$script:ManifestName = 'Nadia_Trainer_install_manifest.txt'

function Test-GameDir([string]$d) { $d -and (Test-Path -LiteralPath (Join-Path $d 'Game.exe')) -and (Test-Path -LiteralPath (Join-Path $d 'www\data\System.json')) }

function Find-GameDir([string]$Given) {
    if ($Given) {
        $d = $Given.Trim('"').TrimEnd('\')
        if (Test-GameDir $d) { return (Resolve-Path -LiteralPath $d).Path }
        throw "Game.exe and www\data\System.json were not found in '$d'. Drag the Treasure of Nadia game folder onto Install.bat."
    }
    try {
        $p = (Get-ItemProperty -Path $script:GogKey -ErrorAction Stop).path
        if (Test-GameDir $p) { return (Resolve-Path -LiteralPath $p).Path }
    } catch { }
    throw "Could not find the GOG install of Treasure of Nadia (registry key not found). Drag the game folder onto Install.bat."
}

function Assert-GameBuild([string]$Dir) {
    $sys = [IO.File]::ReadAllText((Join-Path $Dir 'www\data\System.json'))
    $t = [regex]::Match($sys, '"gameTitle":"([^"]*)"').Groups[1].Value
    $v = [regex]::Match($sys, '"versionId":(\d+)').Groups[1].Value
    if ($t -ne $script:GameTitle) { throw "System.json gameTitle is '$t', expected '$($script:GameTitle)'. Nothing was changed." }
    if ($v -ne $script:VersionId) { throw "System.json versionId is $v. This pack was made for $($script:VersionId) (GOG build). Nothing was changed." }
    $h = (Get-FileHash -LiteralPath (Join-Path $Dir 'www\js\rpg_core.js') -Algorithm SHA256).Hash
    if ($h -ne $script:CoreSha256) { throw "www\js\rpg_core.js has SHA-256 $h. This pack was made for $($script:CoreSha256). Nothing was changed." }
}

function Sha([string]$Path) { if (Test-Path -LiteralPath $Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash } else { '(absent)' } }
