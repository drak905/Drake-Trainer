param([string]$GamePath)
# Crashlands Vietnamese patch uninstaller. Puts back the original Chinese text files from the backup (hash checked). ASCII only.
# Never touches data.win, Crashlands.exe or trainer files.
. (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'Common.ps1')
try {
    $M = Read-Manifest
    $game = Find-Game $GamePath
    Write-Host "Game folder: $game"
    Assert-Game $game $M
    $bk = Join-Path $game 'VietnamesePatch_backup'
    $restored = 0; $already = 0; $missing = @()
    # check first, change later
    $plan = @()
    foreach ($f in $M.Files) {
        $t = Join-Path $game $f.Rel
        $h = if (Test-Path -LiteralPath $t) { Get-Sha $t } else { '' }
        if ($h -eq $f.Vanilla) { $already++; continue }
        $b = Join-Path $bk $f.Rel
        if ((Test-Path -LiteralPath $b) -and ((Get-Sha $b) -eq $f.Vanilla)) { $plan += $f }
        else { $missing += $f.Rel }
    }
    if ($missing.Count -gt 0) {
        throw "No valid backup for $($missing.Count) file(s), for example $($missing[0]). Nothing was changed. Use Epic Games Launcher > Crashlands > Verify to restore the original files."
    }
    foreach ($f in $plan) {
        $dst = Join-Path $game $f.Rel
        Copy-Item -LiteralPath (Join-Path $bk $f.Rel) -Destination $dst -Force
        if ((Get-Sha $dst) -ne $f.Vanilla) { throw "Restore check failed for $($f.Rel)." }
        $restored++
    }
    if (Test-Path -LiteralPath $bk) { Remove-Item -LiteralPath $bk -Recurse -Force }
    Write-Host "Restored $restored files ($already were already original). The Chinese text files are back."
}
catch {
    Write-Host ""
    Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
