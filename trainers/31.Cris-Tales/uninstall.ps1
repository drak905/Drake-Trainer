[CmdletBinding()]
param(
    [string]$GamePath = '',
    [switch]$Quiet
)

$ErrorActionPreference = 'Stop'

$pluginRelative = 'BepInEx\plugins\CrisTalesTrainer.dll'
$manifestRelative = 'BepInEx\plugins\CrisTalesTrainer.install.json'

function Write-Step([string]$Text) { if (-not $Quiet) { Write-Host ('==> ' + $Text) -ForegroundColor Cyan } }
function Write-Ok([string]$Text) { if (-not $Quiet) { Write-Host ('    ' + $Text) -ForegroundColor Green } }
function Write-Warn([string]$Text) { if (-not $Quiet) { Write-Host ('    WARNING: ' + $Text) -ForegroundColor Yellow } }

function Test-GameFolder([string]$Path) {
    if ([string]::IsNullOrWhiteSpace($Path)) { return $false }
    return (Test-Path -LiteralPath (Join-Path $Path 'Cristales.exe') -PathType Leaf)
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

Write-Step 'Locating Cris Tales installation'
$resolvedGamePath = Find-GameFolder
if (-not $resolvedGamePath) {
    throw 'Cris Tales was not found. Run: Uninstall.bat -GamePath "E:\Path\To\CrisTales"'
}
Write-Ok ('Game folder: ' + $resolvedGamePath)

if (Get-Process 'Cristales' -ErrorAction SilentlyContinue) {
    throw 'Close Cris Tales before uninstalling.'
}

$manifestPath = Join-Path $resolvedGamePath $manifestRelative
$manifest = $null
if (Test-Path -LiteralPath $manifestPath -PathType Leaf) {
    try { $manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json } catch {}
}

$pluginPath = Join-Path $resolvedGamePath $pluginRelative
if (Test-Path -LiteralPath $pluginPath -PathType Leaf) {
    Remove-Item -LiteralPath $pluginPath -Force
    Write-Ok 'Removed CrisTalesTrainer.dll.'
}
if (Test-Path -LiteralPath $manifestPath -PathType Leaf) {
    Remove-Item -LiteralPath $manifestPath -Force
}
$cfgPath = Join-Path $resolvedGamePath 'BepInEx\config\com.research.cristalestrainer.cfg'
if (Test-Path -LiteralPath $cfgPath -PathType Leaf) {
    Remove-Item -LiteralPath $cfgPath -Force -ErrorAction SilentlyContinue
}
foreach ($extra in @('trainer_selftest_report.json', 'trainer_selftest_screenshot.png', 'trainer_selftest.flag')) {
    $ep = Join-Path $resolvedGamePath $extra
    if (Test-Path -LiteralPath $ep) { Remove-Item -LiteralPath $ep -Force -ErrorAction SilentlyContinue }
}

if ($manifest -and $manifest.backupDir -and (Test-Path -LiteralPath $manifest.backupDir -PathType Container)) {
    Write-Step 'Restoring backed-up files'
    foreach ($item in @($manifest.backupItems)) {
        if ([string]::IsNullOrWhiteSpace($item)) { continue }
        $src = Join-Path $manifest.backupDir $item
        if (Test-Path -LiteralPath $src) {
            Copy-Item -LiteralPath $src -Destination $resolvedGamePath -Recurse -Force
            Write-Ok ('Restored ' + $item)
        }
    }
    Remove-Item -LiteralPath $manifest.backupDir -Recurse -Force
}

$pluginsDir = Join-Path $resolvedGamePath 'BepInEx\plugins'
$otherPlugins = @()
if (Test-Path -LiteralPath $pluginsDir -PathType Container) {
    $otherPlugins = @(Get-ChildItem -LiteralPath $pluginsDir -Recurse -Filter '*.dll' -File -ErrorAction SilentlyContinue)
}

if ($otherPlugins.Count -gt 0) {
    Write-Warn 'Other BepInEx plugins are still installed (e.g. CrisTalesVietnamese). Keeping shared BepInEx loader.'
} else {
    $backedItems = if ($manifest -and $manifest.backupItems) { @($manifest.backupItems) } else { @() }
    foreach ($item in @('BepInEx', 'winhttp.dll', 'doorstop_config.ini', '.doorstop_version')) {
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
    Write-Host '  Cris Tales Trainer uninstalled cleanly.' -ForegroundColor Green
    Write-Host ''
}
