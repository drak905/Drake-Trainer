[CmdletBinding()]
param(
    [string]$GamePath = '',
    [switch]$Force,
    [switch]$Quiet
)

$ErrorActionPreference = 'Stop'

$scriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$payloadDir = Join-Path $scriptRoot 'payload'
$packName = 'Cris Tales Vietnamese Language Pack'
$packVersion = '1.0.0'
$pluginDirRel = 'BepInEx\plugins\CrisTalesVietnamese'
$manifestRel = 'BepInEx\plugins\CrisTalesVietnamese.install.json'
$expectedAssemblySha256 = 'DC7B6B220F486ACA03EE5BE35A80F2FD70FC38DAF58FF0C9A56C8EDBDF7C0DEE'

function Write-Step([string]$Text) { if (-not $Quiet) { Write-Host ('==> ' + $Text) -ForegroundColor Cyan } }
function Write-Ok([string]$Text) { if (-not $Quiet) { Write-Host ('    ' + $Text) -ForegroundColor Green } }
function Write-Warn([string]$Text) { if (-not $Quiet) { Write-Host ('    WARNING: ' + $Text) -ForegroundColor Yellow } }

function Test-GameFolder([string]$Path) {
    if ([string]::IsNullOrWhiteSpace($Path)) { return $false }
    if (-not (Test-Path -LiteralPath $Path -PathType Container)) { return $false }
    if (-not (Test-Path -LiteralPath (Join-Path $Path 'Cristales.exe') -PathType Leaf)) { return $false }
    if (-not (Test-Path -LiteralPath (Join-Path $Path 'Cristales_Data\Managed\Assembly-CSharp.dll') -PathType Leaf)) { return $false }
    return $true
}

function Find-GameFolder {
    $candidates = New-Object System.Collections.Generic.List[string]
    if ($GamePath) { $candidates.Add($GamePath) }
    if ($env:CRISTALES_DIR) { $candidates.Add($env:CRISTALES_DIR) }

    $eglv2 = Join-Path $env:LOCALAPPDATA 'com.epicgames.eglv2\installations.jsonl'
    if (Test-Path -LiteralPath $eglv2 -PathType Leaf) {
        $v2Dirs = New-Object System.Collections.Generic.List[string]
        foreach ($line in (Get-Content -LiteralPath $eglv2 -ErrorAction SilentlyContinue)) {
            if ([string]::IsNullOrWhiteSpace($line)) { continue }
            try {
                $row = $line | ConvertFrom-Json
                if ($row.launchExecutable -eq 'Cristales.exe' -and $row.dir) {
                    $v2Dirs.Add($row.dir)
                }
            } catch {}
        }
        for ($i = $v2Dirs.Count - 1; $i -ge 0; $i--) {
            $candidates.Add($v2Dirs[$i])
        }
    }

    foreach ($f in (Get-ChildItem "$env:ProgramData\Epic\EpicGamesLauncher\Data\Manifests\*.item" -ErrorAction SilentlyContinue)) {
        try {
            $j = Get-Content -LiteralPath $f.FullName -Raw | ConvertFrom-Json
            if ($j.LaunchExecutable -eq 'Cristales.exe' -and $j.InstallLocation) { $candidates.Add($j.InstallLocation) }
        } catch {}
    }

    foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
        foreach ($rel in @('EpicGames\CrisTales', 'Epic Games\CrisTales', 'Program Files\Epic Games\CrisTales', 'Games\CrisTales', 'SteamLibrary\steamapps\common\Cris Tales', 'Program Files (x86)\Steam\steamapps\common\Cris Tales', 'GOG Games\Cris Tales')) {
            $candidates.Add((Join-Path $d.Root $rel))
        }
    }

    $candidates.Add((Get-Location).Path)
    foreach ($candidate in $candidates) {
        if (Test-GameFolder $candidate) { return (Resolve-Path -LiteralPath $candidate).Path }
    }
    return $null
}

if (-not (Test-Path -LiteralPath $payloadDir -PathType Container)) {
    throw 'Payload folder is missing. Extract the complete portable ZIP archive before running.'
}

Write-Step 'Locating Cris Tales installation'
$resolvedGamePath = Find-GameFolder
if (-not $resolvedGamePath) {
    $prompt = Read-Host 'Cris Tales folder not found automatically. Enter full path containing Cristales.exe'
    if (Test-GameFolder $prompt.Trim('"')) { $resolvedGamePath = (Resolve-Path -LiteralPath $prompt.Trim('"')).Path }
}
if (-not $resolvedGamePath) {
    throw 'Cris Tales was not found. Re-run with: .\install.ps1 -GamePath "E:\Path\To\CrisTales"'
}
Write-Ok ('Game folder: ' + $resolvedGamePath)

if (Get-Process 'Cristales' -ErrorAction SilentlyContinue) {
    throw 'Close Cris Tales before installing.'
}

$asmPath = Join-Path $resolvedGamePath 'Cristales_Data\Managed\Assembly-CSharp.dll'
$asmHash = (Get-FileHash -LiteralPath $asmPath -Algorithm SHA256).Hash.ToUpperInvariant()
if ($asmHash -ne $expectedAssemblySha256 -and -not $Force) {
    Write-Warn ('Assembly-CSharp.dll differs (' + $asmHash.Substring(0, 12) + '...); Articy key-based runtime overlay remains active.')
}

$existingBepInEx = Test-Path -LiteralPath (Join-Path $resolvedGamePath 'BepInEx\core\BepInEx.dll') -PathType Leaf
$backupDir = Join-Path $resolvedGamePath ('_ViPackBackup_' + (Get-Date -Format 'yyyyMMdd_HHmmss'))
$backupItems = @()

if (-not $existingBepInEx) {
    New-Item -ItemType Directory -Force -Path $backupDir | Out-Null
    foreach ($item in @('winhttp.dll', 'doorstop_config.ini', '.doorstop_version', 'BepInEx')) {
        $src = Join-Path $resolvedGamePath $item
        if (Test-Path -LiteralPath $src) {
            Copy-Item -LiteralPath $src -Destination (Join-Path $backupDir $item) -Recurse -Force
            $backupItems += $item
        }
    }
    if ($backupItems.Count -eq 0) {
        Remove-Item -LiteralPath $backupDir -Recurse -Force
        $backupDir = ''
    }
    Write-Step 'Installing BepInEx 5.4.23.3 x64'
    Copy-Item -LiteralPath (Join-Path $payloadDir 'winhttp.dll') -Destination (Join-Path $resolvedGamePath 'winhttp.dll') -Force
    Copy-Item -LiteralPath (Join-Path $payloadDir 'doorstop_config.ini') -Destination (Join-Path $resolvedGamePath 'doorstop_config.ini') -Force
    Copy-Item -LiteralPath (Join-Path $payloadDir '.doorstop_version') -Destination (Join-Path $resolvedGamePath '.doorstop_version') -Force
    Copy-Item -LiteralPath (Join-Path $payloadDir 'BepInEx\core') -Destination (Join-Path $resolvedGamePath 'BepInEx\core') -Recurse -Force
    $srcCfg = Join-Path $payloadDir 'BepInEx\config\BepInEx.cfg'
    if (Test-Path -LiteralPath $srcCfg -PathType Leaf) {
        New-Item -ItemType Directory -Force -Path (Join-Path $resolvedGamePath 'BepInEx\config') | Out-Null
        Copy-Item -LiteralPath $srcCfg -Destination (Join-Path $resolvedGamePath 'BepInEx\config\BepInEx.cfg') -Force
    }
    Write-Ok 'BepInEx 5.4.23.3 x64 installed.'
} else {
    Write-Ok 'Existing BepInEx detected; keeping existing loader and plugins.'
    $backupDir = ''
    $doorstop = Join-Path $resolvedGamePath 'doorstop_config.ini'
    if (Test-Path -LiteralPath $doorstop -PathType Leaf) {
        $txt = Get-Content -LiteralPath $doorstop -Raw
        if ($txt -match 'ignore_disable_switch\s*=\s*false') {
            $txt = $txt -replace 'ignore_disable_switch\s*=\s*false', 'ignore_disable_switch = true'
            Set-Content -LiteralPath $doorstop -Value $txt -Encoding ASCII
        }
    }
    $bepCfg = Join-Path $resolvedGamePath 'BepInEx\config\BepInEx.cfg'
    if (Test-Path -LiteralPath $bepCfg -PathType Leaf) {
        $ct = Get-Content -LiteralPath $bepCfg -Raw
        if ($ct -match 'HideManagerGameObject\s*=\s*false') {
            $ct = $ct -replace 'HideManagerGameObject\s*=\s*false', 'HideManagerGameObject = true'
            Set-Content -LiteralPath $bepCfg -Value $ct -Encoding UTF8
        }
    } else {
        $srcCfg = Join-Path $payloadDir 'BepInEx\config\BepInEx.cfg'
        if (Test-Path -LiteralPath $srcCfg -PathType Leaf) {
            New-Item -ItemType Directory -Force -Path (Split-Path -Parent $bepCfg) | Out-Null
            Copy-Item -LiteralPath $srcCfg -Destination $bepCfg -Force
        }
    }
}

Write-Step 'Installing Vietnamese plugin and NotoSans fonts'
$srcPluginDir = Join-Path $payloadDir $pluginDirRel
$dstPluginDir = Join-Path $resolvedGamePath $pluginDirRel
New-Item -ItemType Directory -Force -Path $dstPluginDir | Out-Null
foreach ($f in (Get-ChildItem -LiteralPath $srcPluginDir -File)) {
    Copy-Item -LiteralPath $f.FullName -Destination (Join-Path $dstPluginDir $f.Name) -Force
}
Write-Ok ('Installed ' + $pluginDirRel)

$srcDllHash = (Get-FileHash -LiteralPath (Join-Path $srcPluginDir 'CrisTalesVietnamese.dll') -Algorithm SHA256).Hash.ToUpperInvariant()
$dllHash = (Get-FileHash -LiteralPath (Join-Path $dstPluginDir 'CrisTalesVietnamese.dll') -Algorithm SHA256).Hash.ToUpperInvariant()
if ($dllHash -ne $srcDllHash) { throw 'Plugin copy SHA256 verification failed.' }

$manifest = [ordered]@{
    pack = $packName
    version = $packVersion
    installedAt = (Get-Date).ToString('o')
    gamePath = $resolvedGamePath
    gameAssemblySha256 = $asmHash
    bepinexInstalledByPack = (-not $existingBepInEx)
    backupDir = $backupDir
    backupItems = $backupItems
    pluginSha256 = $dllHash
    loader = 'BepInEx 5.4.23.3 x64'
}
$manifest | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $resolvedGamePath $manifestRel) -Encoding UTF8

if (-not $Quiet) {
    Write-Host ''
    Write-Host '  Vietnamese pack installed!' -ForegroundColor Green
    Write-Host ('  Game: ' + $resolvedGamePath)
    Write-Host '  Vietnamese is active by default on launch. Press F10 anytime in-game to toggle Tiếng Việt <-> English.'
    Write-Host ''
}
