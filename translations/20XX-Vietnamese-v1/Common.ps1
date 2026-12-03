# Shared helpers for Install.ps1 / Uninstall.ps1 (20XX Vietnamese patch). ASCII only.
$ErrorActionPreference = 'Stop'
$script:PatchDir = Split-Path -Parent $MyInvocation.MyCommand.Path

function Get-Sha([string]$Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToUpper() }

function Read-Manifest {
    $m = @{ Exe = $null; Exe256 = $null; Files = @() }
    foreach ($l in Get-Content -LiteralPath (Join-Path $script:PatchDir 'patch_manifest.txt')) {
        $p = $l -split ' ', 4
        if ($p[0] -eq 'EXE') { $m.Exe256 = $p[1]; $m.Exe = $p[2] }
        elseif ($p[0] -eq 'FILE') { $m.Files += [pscustomobject]@{ Patched = $p[1]; Vanilla = $p[2]; Rel = $p[3] } }
    }
    $m
}

function Test-GameDir([string]$Dir) {
    if (-not $Dir) { return $false }
    (Test-Path -LiteralPath (Join-Path $Dir '20XX.exe')) -and (Test-Path -LiteralPath (Join-Path $Dir 'data\manifest.omx'))
}

function Find-Game([string]$Given) {
    if ($Given) {
        if (Test-GameDir $Given) { return (Resolve-Path -LiteralPath $Given).Path }
        throw "Not a 20XX folder (20XX.exe or data\manifest.omx missing): $Given"
    }
    $cands = New-Object System.Collections.Generic.List[string]
    # 1. patch folder placed inside, or next to, the game folder
    $cands.Add((Split-Path -Parent $script:PatchDir)); $cands.Add($script:PatchDir); $cands.Add((Get-Location).Path)
    # 2. Epic Games Launcher manifests
    $mdirs = @()
    try {
        $ad = (Get-ItemProperty 'HKLM:\SOFTWARE\WOW6432Node\Epic Games\EpicGamesLauncher' -ErrorAction Stop).AppDataPath
        if ($ad) { $mdirs += (Join-Path $ad 'Manifests') }
    } catch {}
    $mdirs += (Join-Path $env:ProgramData 'Epic\EpicGamesLauncher\Data\Manifests')
    foreach ($md in $mdirs) {
        if (Test-Path -LiteralPath $md) {
            foreach ($f in Get-ChildItem -LiteralPath $md -Filter '*.item' -ErrorAction SilentlyContinue) {
                try {
                    $j = Get-Content -LiteralPath $f.FullName -Raw | ConvertFrom-Json
                    if ($j.LaunchExecutable -eq '20XX.exe' -or $j.DisplayName -eq '20XX') { $cands.Add($j.InstallLocation) }
                } catch {}
            }
        }
    }
    # 3. common folders on every fixed drive
    foreach ($d in Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' }) {
        foreach ($sub in 'EpicGames\TwentyXX', 'Epic Games\TwentyXX', 'Program Files\Epic Games\TwentyXX', 'Program Files (x86)\Epic Games\TwentyXX', 'Games\TwentyXX', 'Games\Epic Games\TwentyXX', 'Games\20XX', 'TwentyXX', '20XX') {
            $cands.Add((Join-Path $d.Root $sub))
        }
    }
    $seen = @{}
    $found = New-Object System.Collections.Generic.List[string]
    foreach ($c in $cands) {
        if ($c -and -not $seen.ContainsKey($c.ToLower()) -and (Test-GameDir $c)) { $seen[$c.ToLower()] = 1; $found.Add($c) }
    }
    # 4. last resort: look for 20XX.exe two levels below each drive root
    if ($found.Count -eq 0) {
        foreach ($d in Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' }) {
            foreach ($e in Get-ChildItem -Path (Join-Path $d.Root '*\20XX.exe'), (Join-Path $d.Root '*\*\20XX.exe'), (Join-Path $d.Root '*\*\*\20XX.exe') -ErrorAction SilentlyContinue) {
                if (Test-GameDir $e.DirectoryName) { $found.Add($e.DirectoryName) }
            }
        }
    }
    if ($found.Count -eq 0) { throw "Could not find 20XX. Run again with the game folder: Install.bat ""D:\Path\To\TwentyXX""" }
    $found[0]
}

function Assert-Game([string]$Game, $M) {
    $h = Get-Sha (Join-Path $Game $M.Exe)
    if ($h -ne $M.Exe256) { throw "This 20XX build is not the one this patch was made for (20XX.exe hash differs). Nothing was changed. Expected v1.42.13 EGS." }
    if (Get-Process -Name '20XX' -ErrorAction SilentlyContinue | Where-Object { $_.Path -and ((Split-Path -Parent $_.Path) -ieq $Game) }) {
        throw "20XX is running. Close the game first."
    }
}
