param([string]$GamePath)
# Crashlands Vietnamese patch installer. Puts Vietnamese into the Chinese (zh-CN) language slot. ASCII only.
# Only the 6 text files listed in patch_manifest.txt are touched. data.win, Crashlands.exe, winmm.dll (trainer) are never changed.
. (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'Common.ps1')
try {
    $M = Read-Manifest
    $game = Find-Game $GamePath
    Write-Host "Game folder: $game"
    Assert-Game $game $M
    $bk = Join-Path $game 'VietnamesePatch_backup'

    # 1. every target file must be original or already patched, nothing else
    $todo = @(); $already = 0
    foreach ($f in $M.Files) {
        $t = Join-Path $game $f.Rel
        if (-not (Test-Path -LiteralPath $t)) { throw "Missing game file: $($f.Rel). Run Epic Verify, then try again." }
        $h = Get-Sha $t
        if ($h -eq $f.Patched) { $already++ }
        elseif ($h -eq $f.Vanilla) { $todo += $f }
        else { throw "$($f.Rel) is neither original nor this patch (changed by another mod?). Nothing was changed. Run Epic Verify to restore the original, then try again." }
    }
    if ($todo.Count -eq 0) { Write-Host "Already installed ($already files). Nothing to do."; return }

    # 2. back up originals (hash checked) before any change
    foreach ($f in $todo) {
        $b = Join-Path $bk $f.Rel
        if (Test-Path -LiteralPath $b) {
            if ((Get-Sha $b) -ne $f.Vanilla) { throw "Backup file is not the original: $($f.Rel). Remove the folder $bk and run Epic Verify." }
            continue
        }
        New-Item -ItemType Directory -Force -Path (Split-Path -Parent $b) | Out-Null
        Copy-Item -LiteralPath (Join-Path $game $f.Rel) -Destination $b
        if ((Get-Sha $b) -ne $f.Vanilla) { throw "Backup copy failed for $($f.Rel)." }
    }
    Write-Host "Backed up $($todo.Count) original files to $bk"

    # 3. copy patched files and verify each one
    $n = 0
    foreach ($f in $todo) {
        $src = Join-Path (Join-Path $script:PatchDir 'files') $f.Rel
        if ((Get-Sha $src) -ne $f.Patched) { throw "Patch file damaged: $($f.Rel). Download the patch again." }
        $dst = Join-Path $game $f.Rel
        Copy-Item -LiteralPath $src -Destination $dst -Force
        if ((Get-Sha $dst) -ne $f.Patched) { throw "Copy check failed for $($f.Rel)." }
        $n++
    }
    Write-Host "Installed $n files."
    Write-Host "Start Crashlands > Settings > Interface > Language: press the RIGHT arrow once until it says 'Tieng Viet'."
    Write-Host "(In the game the Chinese entry is now Vietnamese.)"
}
catch {
    Write-Host ""
    Write-Host "ERROR: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
