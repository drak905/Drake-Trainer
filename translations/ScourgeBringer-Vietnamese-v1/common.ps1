# Shared helpers for the ScourgeBringer Vietnamese patch.
$ErrorActionPreference = 'Stop'

function Fail([string]$Message) {
    Write-Host ''
    Write-Host ('ERROR: ' + $Message) -ForegroundColor Red
    exit 1
}

function Get-Sha256([string]$Path) {
    (Get-FileHash -Algorithm SHA256 -LiteralPath $Path).Hash.ToUpperInvariant()
}

function Test-GameDir([string]$Path) {
    if (-not $Path) { return $false }
    $p = $Path.Trim('"').TrimEnd('\')
    if (-not (Test-Path -LiteralPath $p -PathType Container)) { return $false }
    return (Test-Path -LiteralPath (Join-Path $p 'ScourgeBringer.exe')) -and
           (Test-Path -LiteralPath (Join-Path $p 'Content\Localizations'))
}

function Add-Candidate([System.Collections.Generic.List[string]]$List, [string]$Path) {
    if ($Path -and -not $List.Contains($Path)) { $List.Add($Path) }
}

function Find-ScourgeBringerDir([string]$Explicit) {
    $candidates = [System.Collections.Generic.List[string]]::new()
    Add-Candidate $candidates $Explicit
    Add-Candidate $candidates $env:SCOURGEBRINGER_DIR

    # Epic Games Launcher manifests
    $manifestDir = Join-Path $env:ProgramData 'Epic\EpicGamesLauncher\Data\Manifests'
    if (Test-Path -LiteralPath $manifestDir) {
        foreach ($file in (Get-ChildItem -LiteralPath $manifestDir -Filter '*.item' -File -ErrorAction SilentlyContinue)) {
            try {
                $json = Get-Content -LiteralPath $file.FullName -Raw | ConvertFrom-Json
                $name = [string]$json.DisplayName
                $app = [string]$json.AppName
                $loc = [string]$json.InstallLocation
                if ($loc -and (($name -match 'Scourge') -or ($app -match 'Scourge') -or ($loc -match 'Scourge'))) {
                    Add-Candidate $candidates $loc
                }
            } catch { }
        }
    }

    # Steam libraries
    $steam = ''
    foreach ($key in @('HKCU:\Software\Valve\Steam', 'HKLM:\SOFTWARE\WOW6432Node\Valve\Steam', 'HKLM:\SOFTWARE\Valve\Steam')) {
        try {
            $v = (Get-ItemProperty -LiteralPath $key -ErrorAction Stop).SteamPath
            if ($v) { $steam = $v; break }
        } catch { }
    }
    if ($steam) {
        Add-Candidate $candidates (Join-Path $steam 'steamapps\common\ScourgeBringer')
        $libraryFile = Join-Path $steam 'steamapps\libraryfolders.vdf'
        if (Test-Path -LiteralPath $libraryFile) {
            foreach ($line in (Get-Content -LiteralPath $libraryFile -ErrorAction SilentlyContinue)) {
                if ($line -match '"path"\s+"([^"]+)"') {
                    Add-Candidate $candidates (Join-Path $Matches[1].Replace('\\', '\') 'steamapps\common\ScourgeBringer')
                }
            }
        }
    }

    # GOG registry entries
    foreach ($root in @('HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games', 'HKLM:\SOFTWARE\GOG.com\Games', 'HKCU:\SOFTWARE\GOG.com\Games')) {
        if (Test-Path -LiteralPath $root) {
            foreach ($key in (Get-ChildItem -LiteralPath $root -ErrorAction SilentlyContinue)) {
                try {
                    $props = Get-ItemProperty -LiteralPath $key.PSPath -ErrorAction Stop
                    if (([string]$props.gameName -match 'Scourge') -or ([string]$props.path -match 'Scourge')) {
                        Add-Candidate $candidates ([string]$props.path)
                    }
                } catch { }
            }
        }
    }

    # Common install locations on every drive
    $relative = @(
        'EpicGames\Scourgebringer',
        'Epic Games\ScourgeBringer',
        'Program Files\Epic Games\ScourgeBringer',
        'SteamLibrary\steamapps\common\ScourgeBringer',
        'GOG Games\ScourgeBringer'
    )
    foreach ($drive in (Get-PSDrive -PSProvider FileSystem -ErrorAction SilentlyContinue)) {
        foreach ($rel in $relative) {
            Add-Candidate $candidates (Join-Path ($drive.Root) $rel)
        }
    }

    foreach ($candidate in $candidates) {
        if (Test-GameDir $candidate) {
            return (Resolve-Path -LiteralPath $candidate).Path
        }
    }
    return $null
}

function Find-GameSettings {
    $profileDir = $env:USERPROFILE
    if (-not $profileDir) { $profileDir = [Environment]::GetFolderPath('UserProfile') }
    if (-not $profileDir) { return $null }
    $file = Join-Path $profileDir 'AppData\LocalLow\Flying Oak Games\ScourgeBringer\settings.ini'
    if (Test-Path -LiteralPath $file) { return (Resolve-Path -LiteralPath $file).Path }
    return $null
}

function Get-IniValue([string]$Text, [string]$Key) {
    $m = [regex]::Match($Text, '(?m)^' + [regex]::Escape($Key) + '=(.*)$')
    if ($m.Success) { return $m.Groups[1].Value.Trim() }
    return $null
}

function Set-IniValue([string]$Text, [string]$Key, [string]$Value) {
    $pattern = '(?m)^' + [regex]::Escape($Key) + '=.*$'
    if ([regex]::IsMatch($Text, $pattern)) {
        return [regex]::Replace($Text, $pattern, $Key + '=' + $Value)
    }
    $nl = if ($Text.Contains("`r`n")) { "`r`n" } else { "`n" }
    if ($Text.Length -and -not $Text.EndsWith("`n")) { $Text += $nl }
    return $Text + $Key + '=' + $Value + $nl
}

function Assert-GameNotRunning([string]$GameDir) {
    $exe = (Join-Path $GameDir 'ScourgeBringer.exe').ToLowerInvariant()
    $running = Get-Process -Name 'ScourgeBringer' -ErrorAction SilentlyContinue | Where-Object {
        try { $_.Path -and $_.Path.ToLowerInvariant() -eq $exe } catch { $false }
    }
    if ($running) {
        Fail ('ScourgeBringer is running (PID ' + $running[0].Id + '). Close the game first.')
    }
}
