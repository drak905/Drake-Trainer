param([string]$GameDir = '')
# Removes only the trainer: its classPath entry, its mainClass change, SpaceGrunts2Trainer.jar and SpaceGrunts2Trainer\.
# A Vietnamese pack entry (SpaceGrunts2VI.jar) is left exactly as it is.
. (Join-Path $PSScriptRoot 'common.ps1')
try {
    $dir = Find-GameDir $GameDir
    Write-Host "Game folder: $dir"
    Assert-GameNotRunning $dir

    if (Test-Path -LiteralPath (Sg-ConfigPath $dir)) {
        $st = Sg-ConfigState $dir
        if ($st.Trainer -or $st.MainClass -ne $script:SgOriginalMain) { [void](Sg-SetPack $dir 'trainer' $false) }
    }
    foreach ($p in @((Join-Path $dir $script:SgTrainerJar), (Join-Path $dir $script:ManifestName))) { if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force } }
    $td = Join-Path $dir $script:TrainerDir
    if (Test-Path -LiteralPath $td) { Remove-Item -LiteralPath $td -Recurse -Force }
    Write-Host ''
    Write-Host 'Trainer removed.'
    exit 0
} catch {
    Write-Host ''
    Write-Host "NOT UNINSTALLED: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
