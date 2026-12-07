[CmdletBinding()]
param(
    [ValidateSet('Install', 'Uninstall')][string] $Action = 'Install',
    [string] $GamePath
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem

function Get-BytesHash([byte[]] $Bytes) {
    $sha = [Security.Cryptography.SHA256]::Create()
    try { [BitConverter]::ToString($sha.ComputeHash($Bytes)).Replace('-', '') }
    finally { $sha.Dispose() }
}

function Read-Entry($Archive, [string] $Name) {
    $entry = $Archive.GetEntry($Name)
    if ($null -eq $entry) { throw "Missing archive entry $Name" }
    $stream = $entry.Open()
    $bytes = [IO.MemoryStream]::new()
    try {
        $stream.CopyTo($bytes)
        ,$bytes.ToArray()
    } finally {
        $stream.Dispose()
        $bytes.Dispose()
    }
}

function Put-Entry($Archive, [string] $Name, [byte[]] $Bytes) {
    $stream = $Archive.CreateEntry($Name).Open()
    try { $stream.Write($Bytes, 0, $Bytes.Length) }
    finally { $stream.Dispose() }
}

function Expand-Delta([byte[]] $Original, [byte[]] $Delta) {
    $reader = [IO.BinaryReader]::new([IO.MemoryStream]::new($Delta))
    $result = [IO.MemoryStream]::new()
    try {
        while ($reader.BaseStream.Position -lt $reader.BaseStream.Length) {
            $offset = $reader.ReadInt32()
            $length = $reader.ReadInt32()
            if ($length -le 0 -or ($result.Length + $length) -gt 1000000) { throw 'Invalid class delta size.' }
            if ($offset -eq -1) {
                $literal = $reader.ReadBytes($length)
                if ($literal.Length -ne $length) { throw 'Truncated class delta.' }
                $result.Write($literal, 0, $length)
            } else {
                $result.Write($Original, $offset, $length)
            }
        }
        ,$result.ToArray()
    } finally {
        $reader.Dispose()
        $result.Dispose()
    }
}

if (-not $GamePath) {
    $registry = Get-ItemProperty -LiteralPath 'HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1276268370' -ErrorAction SilentlyContinue
    foreach ($candidate in @($registry.path, 'E:\GOGGalaxy\Snake Core', "$env:ProgramFiles\GOG Galaxy\Games\Snake Core")) {
        if ($candidate -and (Test-Path -LiteralPath (Join-Path $candidate 'Snake Core.jar'))) {
            $GamePath = $candidate
            break
        }
    }
}
if (-not $GamePath) { $GamePath = Read-Host 'Enter the Snake Core game folder' }
$root = (Resolve-Path -LiteralPath $GamePath.Trim('"')).Path
$basePath = Join-Path $root 'Snake Core.jar'
$config = Join-Path $root 'app\Snake Core.json'
$backup = "$config.drake-vanilla"
$overlay = Join-Path $root 'Drake-SnakeCore.jar'
$statePath = Join-Path $root 'Drake-SnakeCore.install.json'
if (-not (Test-Path -LiteralPath (Join-Path $root 'Snake Core.exe')) -or
    -not (Test-Path -LiteralPath $config) -or -not (Test-Path -LiteralPath $basePath)) {
    throw 'This folder is missing the GOG launcher, launcher configuration, or game JAR.'
}
if (Get-Process -Name 'Snake Core' -ErrorAction SilentlyContinue) { throw 'Close Snake Core before continuing.' }
$lock = [IO.FileStream]::new((Join-Path $root 'Drake-SnakeCore.lock'), [IO.FileMode]::OpenOrCreate, [IO.FileAccess]::ReadWrite, [IO.FileShare]::None, 4096, [IO.FileOptions]::DeleteOnClose)
try {
    if ($Action -eq 'Uninstall') {
        if (-not (Test-Path -LiteralPath $statePath)) {
            if ((Test-Path -LiteralPath $backup) -or (Test-Path -LiteralPath $overlay)) {
                throw 'Trainer files exist without an installation record. Inspect the launcher configuration and its .drake-vanilla backup.'
            }
            Write-Host 'Snake Core trainer is already uninstalled.'
            return
        }
        $state = Get-Content -Raw -LiteralPath $statePath | ConvertFrom-Json
        $currentHash = (Get-FileHash -LiteralPath $config).Hash
        if ($currentHash -eq $state.patchedConfig) {
            if (-not (Test-Path -LiteralPath $backup) -or (Get-FileHash -LiteralPath $backup).Hash -ne $state.originalConfig) {
                throw 'The original launcher configuration backup is missing or changed.'
            }
            [IO.File]::Replace($backup, $config, "$backup.removed")
            Remove-Item -LiteralPath "$backup.removed"
        } elseif ($currentHash -ne $state.originalConfig) {
            throw 'The launcher configuration changed after installation. Restore the configuration from its .drake-vanilla backup before retrying.'
        }
        foreach ($file in @($backup, $overlay, $statePath)) {
            if (Test-Path -LiteralPath $file) { Remove-Item -LiteralPath $file }
        }
        Write-Host 'Snake Core trainer and Vietnamese patch removed.'
        return
    }

    if ((Get-FileHash -LiteralPath $basePath).Hash -ne '2C12F9AA1CBF875AFB4266086C651B625D99AE1A99155820E3107839CA99BB3C') {
        throw 'Unsupported game JAR. This patch requires Snake Core 1.6.1, GOG build 59858667114583676.'
    }
    if (Test-Path -LiteralPath $statePath) {
        $state = Get-Content -Raw -LiteralPath $statePath | ConvertFrom-Json
        if ((Test-Path -LiteralPath $backup) -and (Test-Path -LiteralPath $overlay) -and
            (Get-FileHash -LiteralPath $backup).Hash -eq $state.originalConfig -and
            (Get-FileHash -LiteralPath $overlay).Hash -eq $state.overlay -and
            (Get-FileHash -LiteralPath $config).Hash -eq $state.patchedConfig) {
            Write-Host 'Snake Core trainer is already installed.'
            return
        }
        throw 'An incomplete installation exists. Run Uninstall.bat before reinstalling.'
    }
    if ((Test-Path -LiteralPath $backup) -or (Test-Path -LiteralPath $overlay)) { throw 'A trainer backup or JAR already exists.' }

    $launch = Get-Content -Raw -LiteralPath $config | ConvertFrom-Json
    if ($launch.mainClass -ne 'com.orangepixel.snakecore.desktop.DesktopLauncher' -or
        @($launch.classPath).Count -ne 1 -or $launch.classPath[0] -ne 'Snake Core.jar') {
        throw 'Unsupported launcher configuration.'
    }
    $tempName = [Guid]::NewGuid().ToString('N')
    $tempOverlay = Join-Path $root "Drake-SnakeCore.$tempName.tmp"
    $tempConfig = "$config.$tempName.tmp"
    $publishedOverlay = $false
    $publishedState = $false
    $committed = $false
    try {
        $payload = $base = $new = $null
        try {
            $payload = [IO.Compression.ZipFile]::OpenRead((Join-Path $PSScriptRoot 'payload.zip'))
            $base = [IO.Compression.ZipFile]::OpenRead($basePath)
            $new = [IO.Compression.ZipFile]::Open($tempOverlay, 'Create')
            $manifest = [Text.Encoding]::UTF8.GetString((Read-Entry $payload 'manifest.json')) | ConvertFrom-Json
            foreach ($entry in $manifest) {
                $bytes = Read-Entry $base $entry.name
                if ((Get-BytesHash $bytes) -ne $entry.source) { throw "Source class mismatch: $($entry.name)" }
                $patched = Expand-Delta $bytes (Read-Entry $payload "delta/$($entry.name)")
                if ((Get-BytesHash $patched) -ne $entry.result) { throw "Patched class mismatch: $($entry.name)" }
                Put-Entry $new $entry.name $patched
            }
            foreach ($entry in $payload.Entries) {
                if ($entry.FullName.StartsWith('files/')) {
                    Put-Entry $new $entry.FullName.Substring(6) (Read-Entry $payload $entry.FullName)
                }
            }
        } finally {
            foreach ($archive in @($new, $base, $payload)) { if ($null -ne $archive) { $archive.Dispose() } }
        }

        $launch.classPath = @('Drake-SnakeCore.jar') + @($launch.classPath)
        $configText = $launch | ConvertTo-Json -Depth 16 -Compress
        [IO.File]::WriteAllText($tempConfig, $configText)
        $state = [ordered]@{
            originalConfig = (Get-FileHash -LiteralPath $config).Hash
            patchedConfig = (Get-FileHash -LiteralPath $tempConfig).Hash
            overlay = (Get-FileHash -LiteralPath $tempOverlay).Hash
        }
        [IO.File]::Move($tempOverlay, $overlay)
        $publishedOverlay = $true
        [IO.File]::WriteAllText($statePath, ($state | ConvertTo-Json))
        $publishedState = $true
        [IO.File]::Replace($tempConfig, $config, $backup)
        $committed = $true
        Write-Host 'Snake Core trainer installed. Launch Snake Core.exe and press F11 for the menu or F12 for Vietnamese.'
    } finally {
        if (-not $committed) {
            if ($publishedState) { Remove-Item -LiteralPath $statePath }
            if ($publishedOverlay) { Remove-Item -LiteralPath $overlay }
        }
        foreach ($file in @($tempOverlay, $tempConfig)) {
            if (Test-Path -LiteralPath $file) { Remove-Item -LiteralPath $file }
        }
    }
} finally {
    $lock.Dispose()
}
