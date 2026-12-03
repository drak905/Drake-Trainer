[CmdletBinding()]
param(
    [string]$GamePath = '',
    [switch]$Force,
    [switch]$Quiet
)

$ErrorActionPreference = 'Stop'

$scriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$payloadDir = Join-Path $scriptRoot 'payload'
$trainerName = 'Knightica In-Game Trainer'
$trainerVersion = '1.0.0'
$pluginRelative = 'BepInEx\plugins\KnighticaTrainer.dll'
$manifestRelative = 'BepInEx\plugins\KnighticaTrainer.install.json'
$expectedAssemblySha256 = 'A8C1DDAE4AC210F68AEDADECFFF50AADF456B9BB7B92E0FF7BEFA755AA9B6483'

function Write-Step([string]$Text) { if (-not $Quiet) { Write-Host ('==> ' + $Text) -ForegroundColor Cyan } }
function Write-Ok([string]$Text) { if (-not $Quiet) { Write-Host ('    ' + $Text) -ForegroundColor Green } }
function Write-Warn([string]$Text) { if (-not $Quiet) { Write-Host ('    WARNING: ' + $Text) -ForegroundColor Yellow } }

function Test-GameFolder([string]$Path) {
    if ([string]::IsNullOrWhiteSpace($Path)) { return $false }
    if (-not (Test-Path -LiteralPath $Path -PathType Container)) { return $false }
    if (-not (Test-Path -LiteralPath (Join-Path $Path 'Knightica.exe') -PathType Leaf)) { return $false }
    if (-not (Test-Path -LiteralPath (Join-Path $Path 'Knightica_Data\Managed\Assembly-CSharp.dll') -PathType Leaf)) { return $false }
    return $true
}

function Find-GameFolder {
    $candidates = New-Object System.Collections.Generic.List[string]
    if ($GamePath) { $candidates.Add($GamePath) }
    if ($env:KNIGHTICA_DIR) { $candidates.Add($env:KNIGHTICA_DIR) }
    foreach ($f in (Get-ChildItem "$env:ProgramData\Epic\EpicGamesLauncher\Data\Manifests\*.item" -ErrorAction SilentlyContinue)) {
        try {
            $j = Get-Content -LiteralPath $f.FullName -Raw | ConvertFrom-Json
            if ($j.LaunchExecutable -eq 'Knightica.exe' -and $j.InstallLocation) { $candidates.Add($j.InstallLocation) }
        } catch {}
    }
    foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
        foreach ($rel in @('EpicGames\KnighticavleXT', 'EpicGames\Knightica', 'Epic Games\Knightica', 'Program Files\Epic Games\Knightica', 'Games\Knightica', 'SteamLibrary\steamapps\common\Knightica', 'Program Files (x86)\Steam\steamapps\common\Knightica', 'GOG Games\Knightica')) {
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

Write-Step 'Locating Knightica installation'
$resolvedGamePath = Find-GameFolder
if (-not $resolvedGamePath) {
    $prompt = Read-Host 'Knightica folder not found automatically. Enter full path containing Knightica.exe'
    if (Test-GameFolder $prompt.Trim('"')) { $resolvedGamePath = (Resolve-Path -LiteralPath $prompt.Trim('"')).Path }
}
if (-not $resolvedGamePath) {
    throw 'Knightica was not found. Re-run with: .\install.ps1 -GamePath "E:\Path\To\Knightica"'
}
Write-Ok ('Game folder: ' + $resolvedGamePath)

if (Get-Process 'Knightica' -ErrorAction SilentlyContinue) {
    throw 'Close Knightica before installing.'
}

Write-Step 'Checking game build'
$asmPath = Join-Path $resolvedGamePath 'Knightica_Data\Managed\Assembly-CSharp.dll'
$asmHash = (Get-FileHash -LiteralPath $asmPath -Algorithm SHA256).Hash.ToUpperInvariant()
if ($asmHash -ne $expectedAssemblySha256) {
    Write-Warn ('Assembly-CSharp.dll SHA256: ' + $asmHash)
    Write-Warn ('Tested build SHA256:      ' + $expectedAssemblySha256)
    if (-not $Force) {
        Write-Warn 'Continuing anyway — Harmony patches bind by class/method name, or re-run with -Force to suppress.'
    }
} else {
    Write-Ok 'Game build matches the verified build.'
}

$existingBepInEx = Test-Path -LiteralPath (Join-Path $resolvedGamePath 'BepInEx\core\BepInEx.dll') -PathType Leaf
$backupDir = Join-Path $resolvedGamePath ('_TrainerBackup_' + (Get-Date -Format 'yyyyMMdd_HHmmss'))
$backupItems = @()

if (-not $existingBepInEx) {
    Write-Step 'Backing up existing loader files if present'
    New-Item -ItemType Directory -Force -Path $backupDir | Out-Null
    foreach ($item in @('winhttp.dll', 'doorstop_config.ini', '.doorstop_version', 'BepInEx')) {
        $src = Join-Path $resolvedGamePath $item
        if (Test-Path -LiteralPath $src) {
            Copy-Item -LiteralPath $src -Destination (Join-Path $backupDir $item) -Recurse -Force
            $backupItems += $item
            Write-Ok ('Backed up ' + $item)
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
    Copy-Item -LiteralPath (Join-Path $payloadDir 'BepInEx') -Destination $resolvedGamePath -Recurse -Force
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
            Write-Ok 'Updated doorstop_config.ini (ignore_disable_switch = true).'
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

Write-Step 'Installing KnighticaTrainer.dll'
$pluginsDir = Join-Path $resolvedGamePath 'BepInEx\plugins'
New-Item -ItemType Directory -Force -Path $pluginsDir | Out-Null
$srcPlugin = Join-Path $payloadDir $pluginRelative
$dstPlugin = Join-Path $resolvedGamePath $pluginRelative
Copy-Item -LiteralPath $srcPlugin -Destination $dstPlugin -Force

$installedHash = (Get-FileHash -LiteralPath $dstPlugin -Algorithm SHA256).Hash.ToUpperInvariant()
$payloadHash = (Get-FileHash -LiteralPath $srcPlugin -Algorithm SHA256).Hash.ToUpperInvariant()
if ($installedHash -ne $payloadHash) { throw 'Plugin copy SHA256 verification failed.' }
Write-Ok ('Plugin installed: ' + $pluginRelative)

$manifest = [ordered]@{
    trainer = $trainerName
    version = $trainerVersion
    installedAt = (Get-Date).ToString('o')
    gamePath = $resolvedGamePath
    gameAssemblySha256 = $asmHash
    bepinexInstalledByTrainer = (-not $existingBepInEx)
    backupDir = $backupDir
    backupItems = $backupItems
    pluginSha256 = $installedHash
    loader = 'BepInEx 5.4.23.3 x64'
}
$manifest | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $resolvedGamePath $manifestRelative) -Encoding UTF8

if (-not $Quiet) {
    Write-Host ''
    Write-Host '  Installation complete!' -ForegroundColor Green
    Write-Host ('  Game:    ' + $resolvedGamePath)
    Write-Host '  Hotkeys: Insert/Home = Menu, F1..F9 = Trainer Features.'
    Write-Host ''
}
