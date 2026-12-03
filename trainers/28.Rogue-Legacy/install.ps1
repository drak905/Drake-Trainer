[CmdletBinding()]
param(
    [string]$GamePath = '',
    [switch]$Force,
    [switch]$Quiet
)

$ErrorActionPreference = 'Stop'

$scriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$payloadDir = Join-Path $scriptRoot 'payload'
$trainerName = 'Rogue Legacy In-Game Trainer'
$trainerVersion = '1.0.0'
$pluginRelative = 'Mods\RogueLegacyTrainer.dll'
$assetFolderRelative = 'Mods\RogueLegacyTrainer'
$manifestRelative = 'Mods\RogueLegacyTrainer.install.json'
$expectedExeSha256 = 'FFB72F3AE0E7B6BDE5A7E67590D2AB32EBEBD26BA5982BFE1048B94652BE6103'

function Write-Step([string]$Text) { if (-not $Quiet) { Write-Host ('==> ' + $Text) -ForegroundColor Cyan } }
function Write-Ok([string]$Text) { if (-not $Quiet) { Write-Host ('    ' + $Text) -ForegroundColor Green } }
function Write-Warn([string]$Text) { if (-not $Quiet) { Write-Host ('    WARNING: ' + $Text) -ForegroundColor Yellow } }

function Test-GameFolder([string]$Path) {
    if ([string]::IsNullOrWhiteSpace($Path)) { return $false }
    if (-not (Test-Path -LiteralPath $Path -PathType Container)) { return $false }
    return (Test-Path -LiteralPath (Join-Path $Path 'RogueLegacy.exe') -PathType Leaf)
}

function Find-GameFolder {
    $candidates = New-Object System.Collections.Generic.List[string]
    if ($GamePath) { $candidates.Add($GamePath) }
    if ($env:ROGUE_LEGACY_DIR) { $candidates.Add($env:ROGUE_LEGACY_DIR) }
    foreach ($f in (Get-ChildItem "$env:ProgramData\Epic\EpicGamesLauncher\Data\Manifests\*.item" -ErrorAction SilentlyContinue)) {
        try {
            $j = Get-Content -LiteralPath $f.FullName -Raw | ConvertFrom-Json
            if ($j.LaunchExecutable -eq 'RogueLegacy.exe' -and $j.InstallLocation) { $candidates.Add($j.InstallLocation) }
        } catch {}
    }
    foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
        foreach ($rel in @(
            'EpicGames\RogueLegacy',
            'Epic Games\RogueLegacy',
            'Program Files\Epic Games\RogueLegacy',
            'Games\RogueLegacy',
            'Games\Rogue Legacy',
            'SteamLibrary\steamapps\common\Rogue Legacy',
            'Program Files (x86)\Steam\steamapps\common\Rogue Legacy',
            'GOG Games\Rogue Legacy',
            'GOG Games\RogueLegacy'
        )) {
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

Write-Step 'Locating Rogue Legacy installation'
$resolvedGamePath = Find-GameFolder
if (-not $resolvedGamePath) {
    $prompt = Read-Host 'Rogue Legacy folder not found automatically. Enter full path containing RogueLegacy.exe'
    if (Test-GameFolder $prompt.Trim('"')) { $resolvedGamePath = (Resolve-Path -LiteralPath $prompt.Trim('"')).Path }
}
if (-not $resolvedGamePath) {
    throw 'Rogue Legacy was not found. Re-run with: .\install.ps1 -GamePath "E:\Path\To\RogueLegacy"'
}
Write-Ok ('Game folder: ' + $resolvedGamePath)

if (Get-Process 'RogueLegacy' -ErrorAction SilentlyContinue) {
    throw 'Close Rogue Legacy before installing.'
}

Write-Step 'Checking game build'
$exePath = Join-Path $resolvedGamePath 'RogueLegacy.exe'
$exeHash = (Get-FileHash -LiteralPath $exePath -Algorithm SHA256).Hash.ToUpperInvariant()
if ($exeHash -ne $expectedExeSha256) {
    Write-Warn ('RogueLegacy.exe SHA256: ' + $exeHash)
    Write-Warn ('Tested build SHA256:   ' + $expectedExeSha256)
    if (-not $Force) {
        Write-Warn 'Continuing anyway - Harmony patches bind by class/method name, or re-run with -Force to suppress.'
    }
} else {
    Write-Ok 'Game build matches the verified Epic build (v1.4.1e).'
}

$existingLoader = (Test-Path -LiteralPath (Join-Path $resolvedGamePath 'RLModLoader.dll') -PathType Leaf) -and
                  (Test-Path -LiteralPath (Join-Path $resolvedGamePath 'Mods\Core\0Harmony.dll') -PathType Leaf)
$backupDir = Join-Path $resolvedGamePath ('_TrainerBackup_' + (Get-Date -Format 'yyyyMMdd_HHmmss'))
$backupItems = @()

if (-not $existingLoader) {
    Write-Step 'Backing up existing config/loader files if present'
    New-Item -ItemType Directory -Force -Path $backupDir | Out-Null
    foreach ($item in @('RogueLegacy.exe.config', 'RLModLoader.dll', 'Mods\Core')) {
        $src = Join-Path $resolvedGamePath $item
        if (Test-Path -LiteralPath $src) {
            $dstB = Join-Path $backupDir $item
            New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dstB) | Out-Null
            Copy-Item -LiteralPath $src -Destination $dstB -Recurse -Force
            $backupItems += $item
            Write-Ok ('Backed up ' + $item)
        }
    }
    if ($backupItems.Count -eq 0) {
        Remove-Item -LiteralPath $backupDir -Recurse -Force
        $backupDir = ''
    }
    Write-Step 'Installing shared AppDomainManager loader + HarmonyX (x86)'
    Copy-Item -LiteralPath (Join-Path $payloadDir 'RogueLegacy.exe.config') -Destination (Join-Path $resolvedGamePath 'RogueLegacy.exe.config') -Force
    Copy-Item -LiteralPath (Join-Path $payloadDir 'RLModLoader.dll') -Destination (Join-Path $resolvedGamePath 'RLModLoader.dll') -Force
    New-Item -ItemType Directory -Force -Path (Join-Path $resolvedGamePath 'Mods') | Out-Null
    Copy-Item -LiteralPath (Join-Path $payloadDir 'Mods\Core') -Destination (Join-Path $resolvedGamePath 'Mods') -Recurse -Force
    Write-Ok 'RLModLoader and HarmonyX core installed.'
} else {
    Write-Ok 'Existing RLModLoader detected; preserving shared loader and companion mods.'
    $backupDir = ''
    Copy-Item -LiteralPath (Join-Path $payloadDir 'RogueLegacy.exe.config') -Destination (Join-Path $resolvedGamePath 'RogueLegacy.exe.config') -Force
}

Write-Step 'Installing RogueLegacyTrainer.dll & assets'
$modsDir = Join-Path $resolvedGamePath 'Mods'
$assetDir = Join-Path $resolvedGamePath $assetFolderRelative
New-Item -ItemType Directory -Force -Path $modsDir | Out-Null

$srcPlugin = Join-Path $payloadDir $pluginRelative
$dstPlugin = Join-Path $resolvedGamePath $pluginRelative
Copy-Item -LiteralPath $srcPlugin -Destination $dstPlugin -Force
Copy-Item -LiteralPath (Join-Path $payloadDir $assetFolderRelative) -Destination $modsDir -Recurse -Force

$installedHash = (Get-FileHash -LiteralPath $dstPlugin -Algorithm SHA256).Hash.ToUpperInvariant()
$payloadHash = (Get-FileHash -LiteralPath $srcPlugin -Algorithm SHA256).Hash.ToUpperInvariant()
if ($installedHash -ne $payloadHash) { throw 'Plugin copy SHA256 verification failed.' }
Write-Ok ('Plugin installed: ' + $pluginRelative)

$manifest = [ordered]@{
    trainer = $trainerName
    version = $trainerVersion
    installedAt = (Get-Date).ToString('o')
    gamePath = $resolvedGamePath
    gameExeSha256 = $exeHash
    loaderInstalledByTrainer = (-not $existingLoader)
    backupDir = $backupDir
    backupItems = $backupItems
    pluginSha256 = $installedHash
    loader = 'RLModLoader AppDomainManager (.NET 4.0 x86) + HarmonyX 2.9.0'
}
$manifest | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $resolvedGamePath $manifestRelative) -Encoding UTF8

if (-not $Quiet) {
    Write-Host ''
    Write-Host '  Installation complete!' -ForegroundColor Green
    Write-Host ('  Game:    ' + $resolvedGamePath)
    Write-Host '  Hotkeys: Insert/Home = Menu, F1..F9 = Trainer Features.'
    Write-Host ''
}
