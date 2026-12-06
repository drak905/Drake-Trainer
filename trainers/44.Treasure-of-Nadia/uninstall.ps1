param([string]$GameDir = '')
# Removes only the trainer: its plugins.js line, DrakeTrainer.js, DrakeTrainer.ini and DrakeTrainer.log.
# A Vietnamese pack entry (DrakeVI) is left exactly as it is.
. (Join-Path $PSScriptRoot 'common.ps1')
try {
    $dir = Find-GameDir $GameDir
    Write-Host "Game folder: $dir"
    Pl-AssertGameNotRunning $dir

    # plugins.js first: the list must never name a plugin file that is gone
    if (Test-Path -LiteralPath (Pl-Path $dir)) {
        $st = Pl-State $dir
        if ($st.Trainer) { [void](Pl-SetPack $dir 'trainer' $false) }
    }
    $plug = Join-Path $dir 'www\js\plugins'
    foreach ($n in @($script:PluginFile) + $script:ExtraFiles) { $p = Join-Path $plug $n; if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force } }
    $m = Join-Path $dir $script:ManifestName
    if (Test-Path -LiteralPath $m) { Remove-Item -LiteralPath $m -Force }
    Write-Host ''
    Write-Host 'Trainer removed.'
    exit 0
} catch {
    Write-Host ''
    Write-Host "NOT UNINSTALLED: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
