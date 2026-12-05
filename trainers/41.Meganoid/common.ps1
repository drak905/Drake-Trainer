# Shared helpers for Install / Uninstall of the Meganoid trainer pack.
# The same JSON-merge rules are used by the Vietnamese pack: each pack edits only its own entry,
# by parsing app\Meganoid.json (no text replace).
$ErrorActionPreference = 'Stop'

$script:GameJarSha256   = '84D888AB56FA12A931707A514E5EAAABDC3F509BCDA5A4215F9993D1C8C75738'
$script:GogKey          = 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1438861093'
$script:OriginalMain    = 'com.orangepixel.meganoid2017.DesktopLauncher'
$script:TrainerMain     = 'drake.meganoid.Boot'
$script:TrainerJar      = 'MeganoidTrainer.jar'
$script:TrainerDir      = 'MeganoidTrainer'
$script:ManifestName    = 'Meganoid_Trainer_install_manifest.txt'

function Find-GameDir([string]$Given) {
    if ($Given) {
        $d = $Given.Trim('"').TrimEnd('\')
        if (Test-Path -LiteralPath (Join-Path $d 'Meganoid.jar')) { return (Resolve-Path -LiteralPath $d).Path }
        throw "Meganoid.jar was not found in '$d'. Drag the Meganoid game folder onto Install.bat."
    }
    try {
        $p = (Get-ItemProperty -Path $script:GogKey -ErrorAction Stop).path
        if ($p -and (Test-Path -LiteralPath (Join-Path $p 'Meganoid.jar'))) { return (Resolve-Path -LiteralPath $p).Path }
    } catch { }
    throw "Could not find the GOG install of Meganoid (registry key not found). Drag the game folder onto Install.bat."
}

function Assert-GameBuild([string]$Dir) {
    $h = (Get-FileHash -LiteralPath (Join-Path $Dir 'Meganoid.jar') -Algorithm SHA256).Hash
    if ($h -ne $script:GameJarSha256) {
        throw "Meganoid.jar has SHA-256 $h. This pack was made for $($script:GameJarSha256) (GOG build, v2.2.3). Nothing was changed."
    }
}

function Assert-GameNotRunning([string]$Dir) {
    $exe = (Join-Path $Dir 'Meganoid.exe').ToLowerInvariant()
    $run = Get-Process -ErrorAction SilentlyContinue | Where-Object { try { $_.Path -and $_.Path.ToLowerInvariant() -eq $exe } catch { $false } }
    if ($run) { throw "Meganoid is running from this folder (PID $($run[0].Id)). Close the game and run this again." }
}

function Read-LauncherJson([string]$Dir) {
    $f = Join-Path $Dir 'app\Meganoid.json'
    if (-not (Test-Path -LiteralPath $f)) { throw "app\Meganoid.json is missing." }
    $o = [IO.File]::ReadAllText($f) | ConvertFrom-Json
    if ($null -eq $o.classPath -or $null -eq $o.mainClass) { throw "app\Meganoid.json has an unexpected layout (no classPath or mainClass). Nothing was changed." }
    return $o
}

function Write-LauncherJson([string]$Dir, $Obj) {
    $f = Join-Path $Dir 'app\Meganoid.json'
    $json = $Obj | ConvertTo-Json -Compress -Depth 5
    [IO.File]::WriteAllText($f, $json, (New-Object Text.UTF8Encoding($false)))
}

function Sha([string]$Path) { if (Test-Path -LiteralPath $Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash } else { '(absent)' } }
