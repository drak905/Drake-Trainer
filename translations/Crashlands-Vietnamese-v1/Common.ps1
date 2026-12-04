# Shared helpers for Install.ps1 / Uninstall.ps1 (Crashlands Vietnamese patch). ASCII only.
$ErrorActionPreference = 'Stop'
$script:PatchDir = Split-Path -Parent $MyInvocation.MyCommand.Path

function Get-Sha([string]$Path) { (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToUpper() }

function Read-Manifest {
    $m = @{ Checks = @(); Files = @() }
    foreach ($l in Get-Content -LiteralPath (Join-Path $script:PatchDir 'patch_manifest.txt')) {
        $p = $l -split ' ', 4
        if ($p[0] -eq 'CHECK') { $m.Checks += [pscustomobject]@{ Sha = $p[1]; Rel = $p[2] } }
        elseif ($p[0] -eq 'FILE') { $m.Files += [pscustomobject]@{ Patched = $p[1]; Vanilla = $p[2]; Rel = $p[3] } }
    }
    $m
}

function Test-GameDir([string]$Dir) {
    if (-not $Dir) { return $false }
    (Test-Path -LiteralPath (Join-Path $Dir 'Crashlands.exe')) -and (Test-Path -LiteralPath (Join-Path $Dir 'l10n.json'))
}

function Find-Game([string]$Given) {
    if ($Given) {
        if (Test-GameDir $Given) { return (Resolve-Path -LiteralPath $Given).Path }
        throw "Not a Crashlands folder (Crashlands.exe or l10n.json missing): $Given"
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
                    if ($j.LaunchExecutable -eq 'Crashlands.exe' -or $j.DisplayName -eq 'Crashlands') { $cands.Add($j.InstallLocation) }
                } catch {}
            }
        }
    }
    # 3. common folders on every fixed drive
    foreach ($d in Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' }) {
        foreach ($sub in 'EpicGames\Crashlands', 'Epic Games\Crashlands', 'Program Files\Epic Games\Crashlands', 'Program Files (x86)\Epic Games\Crashlands', 'Games\Crashlands', 'Games\Epic Games\Crashlands', 'Crashlands') {
            $cands.Add((Join-Path $d.Root $sub))
        }
    }
    $seen = @{}
    $found = New-Object System.Collections.Generic.List[string]
    foreach ($c in $cands) {
        if ($c -and -not $seen.ContainsKey($c.ToLower()) -and (Test-GameDir $c)) { $seen[$c.ToLower()] = 1; $found.Add($c) }
    }
    # 4. last resort: look for Crashlands.exe up to three levels below each drive root
    if ($found.Count -eq 0) {
        foreach ($d in Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' }) {
            foreach ($e in Get-ChildItem -Path (Join-Path $d.Root '*\Crashlands.exe'), (Join-Path $d.Root '*\*\Crashlands.exe'), (Join-Path $d.Root '*\*\*\Crashlands.exe') -ErrorAction SilentlyContinue) {
                if (Test-GameDir $e.DirectoryName) { $found.Add($e.DirectoryName) }
            }
        }
    }
    if ($found.Count -eq 0) { throw "Could not find Crashlands. Run again with the game folder: Install.bat ""D:\Path\To\Crashlands""" }
    $found[0]
}

function Assert-Game([string]$Game, $M) {
    foreach ($c in $M.Checks) {
        $t = Join-Path $Game $c.Rel
        if (-not (Test-Path -LiteralPath $t)) { throw "Missing game file: $($c.Rel). Nothing was changed." }
        if ((Get-Sha $t) -ne $c.Sha) { throw "This Crashlands build is not the one this patch was made for ($($c.Rel) differs). Nothing was changed. Expected Crashlands v1.5.139 (Epic Games Store)." }
    }
    if (Get-Process -Name 'Crashlands' -ErrorAction SilentlyContinue | Where-Object { $_.Path -and ((Split-Path -Parent $_.Path) -ieq $Game) }) {
        throw "Crashlands is running. Close the game first."
    }
}
