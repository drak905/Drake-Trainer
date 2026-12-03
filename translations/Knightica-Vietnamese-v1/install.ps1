[CmdletBinding()]
param(
    [string]$GamePath = '',
    [switch]$Force,
    [switch]$Quiet
)

$ErrorActionPreference = 'Stop'

$scriptRoot = Split-Path -Parent $MyInvocation.MyCommand.Path
$payloadDir = Join-Path $scriptRoot 'payload'
$packName = 'Knightica Vietnamese Language Pack'
$packVersion = '1.0.0'
$pluginDirRel = 'BepInEx\plugins\KnighticaVietnamese'
$manifestRel = 'BepInEx\plugins\KnighticaVietnamese.install.json'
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

$asmPath = Join-Path $resolvedGamePath 'Knightica_Data\Managed\Assembly-CSharp.dll'
$asmHash = (Get-FileHash -LiteralPath $asmPath -Algorithm SHA256).Hash.ToUpperInvariant()
if ($asmHash -ne $expectedAssemblySha256 -and -not $Force) {
    Write-Warn ('Assembly-CSharp.dll differs (' + $asmHash.Substring(0, 12) + '...); ID-based + text-hash fallback remains active.')
}

$existingBepInEx = Test-Path -LiteralPath (Join-Path $resolvedGamePath 'BepInEx\core\BepInEx.dll') -PathType Leaf
if (-not $existingBepInEx) {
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

$dllHash = (Get-FileHash -LiteralPath (Join-Path $dstPluginDir 'KnighticaVietnamese.dll') -Algorithm SHA256).Hash.ToUpperInvariant()
$manifest = [ordered]@{
    pack = $packName
    version = $packVersion
    installedAt = (Get-Date).ToString('o')
    gamePath = $resolvedGamePath
    gameAssemblySha256 = $asmHash
    bepinexInstalledByPack = (-not $existingBepInEx)
    pluginSha256 = $dllHash
    loader = 'BepInEx 5.4.23.3 x64'
}
$manifest | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $resolvedGamePath $manifestRel) -Encoding UTF8

if (-not $Quiet) {
    Write-Host ''
    Write-Host '  Vietnamese pack installed!' -ForegroundColor Green
    Write-Host ('  Game: ' + $resolvedGamePath)
    Write-Host '  Launch Knightica -> Settings -> Language -> select "Tieng Viet" (Tiếng Việt).'
    Write-Host ''
}
