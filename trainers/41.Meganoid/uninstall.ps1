param([string]$GameDir = '')
# Removes only the trainer: its classPath entry, its mainClass change, MeganoidTrainer.jar and MeganoidTrainer\.
# A Vietnamese pack entry (MeganoidVI.jar) is left exactly as it is.
. (Join-Path $PSScriptRoot 'common.ps1')
try {
    $dir = Find-GameDir $GameDir
    Write-Host "Game folder: $dir"
    Assert-GameNotRunning $dir

    $jsonPath = Join-Path $dir 'app\Meganoid.json'
    $mf = Join-Path $dir $script:ManifestName
    $restoreMain = $script:OriginalMain
    if (Test-Path -LiteralPath $mf) {
        $m = (Get-Content -LiteralPath $mf | Where-Object { $_ -like 'original_mainClass=*' } | Select-Object -First 1)
        if ($m) { $restoreMain = $m.Substring('original_mainClass='.Length) }
    }

    if (Test-Path -LiteralPath $jsonPath) {
        $o = Read-LauncherJson $dir
        $cp = @($o.classPath | Where-Object { $_ -ne $script:TrainerJar })
        $o.classPath = [string[]]$cp
        if ([string]$o.mainClass -eq $script:TrainerMain) { $o.mainClass = $restoreMain }
        Write-LauncherJson $dir $o
    }

    foreach ($p in @((Join-Path $dir $script:TrainerJar), $mf)) { if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force } }
    $td = Join-Path $dir $script:TrainerDir
    if (Test-Path -LiteralPath $td) { Remove-Item -LiteralPath $td -Recurse -Force }

    # If the json is back to the original content (no other pack left), drop the .orig backup.
    $orig = "$jsonPath.orig"
    if ((Test-Path -LiteralPath $orig) -and (Test-Path -LiteralPath $jsonPath)) {
        $a = (([IO.File]::ReadAllText($orig) | ConvertFrom-Json) | ConvertTo-Json -Compress -Depth 5)
        $b = (([IO.File]::ReadAllText($jsonPath) | ConvertFrom-Json) | ConvertTo-Json -Compress -Depth 5)
        if ($a -eq $b) { Remove-Item -LiteralPath $orig -Force; Write-Host 'app\Meganoid.json is back to the original; backup removed.' }
    }
    Write-Host ''
    Write-Host 'Trainer removed.'
    exit 0
} catch {
    Write-Host ''
    Write-Host "NOT UNINSTALLED: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
