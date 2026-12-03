[CmdletBinding()]
param(
    [string]$GamePath = '',
    [switch]$Quiet
)

$ErrorActionPreference = 'Stop'

$pluginDirRel = 'BepInEx\plugins\KnighticaVietnamese'
$manifestRel = 'BepInEx\plugins\KnighticaVietnamese.install.json'

function Write-Step([string]$Text) { if (-not $Quiet) { Write-Host ('==> ' + $Text) -ForegroundColor Cyan } }
function Write-Ok([string]$Text) { if (-not $Quiet) { Write-Host ('    ' + $Text) -ForegroundColor Green } }
function Write-Warn([string]$Text) { if (-not $Quiet) { Write-Host ('    WARNING: ' + $Text) -ForegroundColor Yellow } }

function Test-GameFolder([string]$Path) {
    if ([string]::IsNullOrWhiteSpace($Path)) { return $false }
    return (Test-Path -LiteralPath (Join-Path $Path 'Knightica.exe') -PathType Leaf)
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
        if (Test-GameFolder $candidate) {
            $full = (Resolve-Path -LiteralPath $candidate).Path
            if (Test-Path -LiteralPath (Join-Path $full $manifestRel) -PathType Leaf) { return $full }
        }
    }
    foreach ($candidate in $candidates) {
        if (Test-GameFolder $candidate) { return (Resolve-Path -LiteralPath $candidate).Path }
    }
    return $null
}

Write-Step 'Locating Knightica installation'
$resolvedGamePath = Find-GameFolder
if (-not $resolvedGamePath) {
    throw 'Knightica was not found. Run: Uninstall.bat -GamePath "E:\Path\To\Knightica"'
}
Write-Ok ('Game folder: ' + $resolvedGamePath)

if (Get-Process 'Knightica' -ErrorAction SilentlyContinue) {
    throw 'Close Knightica before uninstalling.'
}

$manifestPath = Join-Path $resolvedGamePath $manifestRel
$manifest = $null
if (Test-Path -LiteralPath $manifestPath -PathType Leaf) {
    try { $manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json } catch {}
}

$pluginDir = Join-Path $resolvedGamePath $pluginDirRel
if (Test-Path -LiteralPath $pluginDir) {
    Remove-Item -LiteralPath $pluginDir -Recurse -Force
    Write-Ok 'Removed KnighticaVietnamese plugin and fonts.'
}
if (Test-Path -LiteralPath $manifestPath -PathType Leaf) {
    Remove-Item -LiteralPath $manifestPath -Force
}
$cfgPath = Join-Path $resolvedGamePath 'BepInEx\config\com.research.knighticavietnamese.cfg'
if (Test-Path -LiteralPath $cfgPath) { Remove-Item -LiteralPath $cfgPath -Force -ErrorAction SilentlyContinue }
foreach ($extra in @('vi_selftest_report.json', 'vi_selftest_title.png', 'vi_selftest.flag', 'vi_force.flag')) {
    $ep = Join-Path $resolvedGamePath $extra
    if (Test-Path -LiteralPath $ep) { Remove-Item -LiteralPath $ep -Force -ErrorAction SilentlyContinue }
}

$pluginsDir = Join-Path $resolvedGamePath 'BepInEx\plugins'
$otherPlugins = @()
if (Test-Path -LiteralPath $pluginsDir -PathType Container) {
    $otherPlugins = @(Get-ChildItem -LiteralPath $pluginsDir -Recurse -Filter '*.dll' -File -ErrorAction SilentlyContinue)
}

if ($otherPlugins.Count -gt 0) {
    Write-Warn 'Other BepInEx plugins are still installed (e.g. KnighticaTrainer). Keeping shared BepInEx loader.'
} else {
    foreach ($item in @('BepInEx', 'winhttp.dll', 'doorstop_config.ini', '.doorstop_version')) {
        $p = Join-Path $resolvedGamePath $item
        if (Test-Path -LiteralPath $p) {
            Remove-Item -LiteralPath $p -Recurse -Force
            Write-Ok ('Removed ' + $item)
        }
    }
}

if (-not $Quiet) {
    Write-Host ''
    Write-Host '  Knightica Vietnamese pack uninstalled cleanly.' -ForegroundColor Green
    Write-Host ''
}
