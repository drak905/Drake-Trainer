[CmdletBinding()]
param(
    [string]$GamePath = '',
    [switch]$Quiet
)

$ErrorActionPreference = 'Stop'

$pluginRelative = 'Mods\RogueLegacyVietnamese.dll'
$assetFolderRelative = 'Mods\RogueLegacyVietnamese'
$manifestRelative = 'Mods\RogueLegacyVietnamese.install.json'
$cfgRelative = 'Mods\RogueLegacyVietnamese.cfg'
$logRelative = 'Mods\RogueLegacyVietnamese.log'

function Write-Step([string]$Text) { if (-not $Quiet) { Write-Host ('==> ' + $Text) -ForegroundColor Cyan } }
function Write-Ok([string]$Text) { if (-not $Quiet) { Write-Host ('    ' + $Text) -ForegroundColor Green } }
function Write-Warn([string]$Text) { if (-not $Quiet) { Write-Host ('    WARNING: ' + $Text) -ForegroundColor Yellow } }

function Test-GameFolder([string]$Path) {
    if ([string]::IsNullOrWhiteSpace($Path)) { return $false }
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
        if (Test-GameFolder $candidate) {
            $full = (Resolve-Path -LiteralPath $candidate).Path
            if (Test-Path -LiteralPath (Join-Path $full $manifestRelative) -PathType Leaf) { return $full }
        }
    }
    foreach ($candidate in $candidates) {
        if (Test-GameFolder $candidate) { return (Resolve-Path -LiteralPath $candidate).Path }
    }
    return $null
}

Write-Step 'Locating Rogue Legacy installation'
$resolvedGamePath = Find-GameFolder
if (-not $resolvedGamePath) {
    throw 'Rogue Legacy was not found. Run: .\uninstall.ps1 -GamePath "E:\Path\To\RogueLegacy"'
}
Write-Ok ('Game folder: ' + $resolvedGamePath)

if (Get-Process 'RogueLegacy' -ErrorAction SilentlyContinue) {
    throw 'Close Rogue Legacy before uninstalling.'
}

$manifestPath = Join-Path $resolvedGamePath $manifestRelative
$manifest = $null
if (Test-Path -LiteralPath $manifestPath -PathType Leaf) {
    try { $manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json } catch {}
}

foreach ($rel in @($pluginRelative, $manifestRelative, $cfgRelative, $logRelative, 'vi_selftest_report.json', 'vi_selftest_title.png')) {
    $p = Join-Path $resolvedGamePath $rel
    if (Test-Path -LiteralPath $p -PathType Leaf) {
        Remove-Item -LiteralPath $p -Force -ErrorAction SilentlyContinue
        Write-Ok ('Removed ' + $rel)
    }
}
$assetDir = Join-Path $resolvedGamePath $assetFolderRelative
if (Test-Path -LiteralPath $assetDir -PathType Container) {
    Remove-Item -LiteralPath $assetDir -Recurse -Force
    Write-Ok ('Removed ' + $assetFolderRelative)
}

if ($manifest -and $manifest.backupDir -and (Test-Path -LiteralPath $manifest.backupDir -PathType Container)) {
    Write-Step 'Restoring backed-up files'
    foreach ($item in @($manifest.backupItems)) {
        if ([string]::IsNullOrWhiteSpace($item)) { continue }
        $src = Join-Path $manifest.backupDir $item
        $dst = Join-Path $resolvedGamePath $item
        if (Test-Path -LiteralPath $src) {
            New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dst) | Out-Null
            Copy-Item -LiteralPath $src -Destination $dst -Recurse -Force
            Write-Ok ('Restored ' + $item)
        }
    }
    Remove-Item -LiteralPath $manifest.backupDir -Recurse -Force
}

$modsDir = Join-Path $resolvedGamePath 'Mods'
$otherPlugins = @()
if (Test-Path -LiteralPath $modsDir -PathType Container) {
    $otherPlugins = @(Get-ChildItem -LiteralPath $modsDir -Filter '*.dll' -File -ErrorAction SilentlyContinue)
}

if ($otherPlugins.Count -gt 0) {
    Write-Warn 'Other mods are still installed (e.g. RogueLegacyTrainer). Keeping shared RLModLoader.'
} else {
    Write-Step 'Removing shared RLModLoader & HarmonyX core (no remaining mods)'
    $backedItems = if ($manifest -and $manifest.backupItems) { @($manifest.backupItems) } else { @() }
    foreach ($item in @('Mods', 'RLModLoader.dll', 'RogueLegacy.exe.config')) {
        if ($backedItems -contains $item) { continue }
        $p = Join-Path $resolvedGamePath $item
        if (Test-Path -LiteralPath $p) {
            Remove-Item -LiteralPath $p -Recurse -Force
            Write-Ok ('Removed ' + $item)
        }
    }
}

if (-not $Quiet) {
    Write-Host ''
    Write-Host '  Go cai dat ban Viet hoa thanh cong!' -ForegroundColor Green
    Write-Host ''
}
