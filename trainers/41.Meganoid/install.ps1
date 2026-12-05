param([string]$GameDir = '')
# Meganoid Trainer v1 installer. Edits only app\Meganoid.json (by JSON parse) and adds
# MeganoidTrainer.jar + MeganoidTrainer\. Meganoid.exe, Meganoid.jar and runtime\ are never touched.
. (Join-Path $PSScriptRoot 'common.ps1')
try {
    $dir = Find-GameDir $GameDir
    Write-Host "Game folder: $dir"
    Assert-GameBuild $dir
    Assert-GameNotRunning $dir

    $payloadJar = Join-Path $PSScriptRoot "payload\$($script:TrainerJar)"
    if (-not (Test-Path -LiteralPath $payloadJar)) { throw "payload\$($script:TrainerJar) is missing from the pack." }

    $jsonPath = Join-Path $dir 'app\Meganoid.json'
    $before = Sha $jsonPath
    $o = Read-LauncherJson $dir
    $main = [string]$o.mainClass
    if ($main -ne $script:OriginalMain -and $main -ne $script:TrainerMain) {
        throw "mainClass is '$main'. Another tool changed it. Nothing was changed."
    }

    # Back up the original once (whichever pack installs first does this).
    $orig = "$jsonPath.orig"
    if (-not (Test-Path -LiteralPath $orig)) { Copy-Item -LiteralPath $jsonPath -Destination $orig; Write-Host "Backup: app\Meganoid.json.orig" }

    # Copy files first, then edit the json last, so a failure never leaves a json that points to a missing jar.
    Copy-Item -LiteralPath $payloadJar -Destination (Join-Path $dir $script:TrainerJar) -Force
    $td = Join-Path $dir $script:TrainerDir
    New-Item -ItemType Directory -Force $td | Out-Null
    $ini = Join-Path $td 'meganoid_trainer.ini'
    if (-not (Test-Path -LiteralPath $ini)) { Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'payload\MeganoidTrainer\meganoid_trainer.ini') -Destination $ini }

    # Own the manifest: remember the mainClass we replaced (only on first install).
    $mf = Join-Path $dir $script:ManifestName
    $prevMain = $script:OriginalMain
    if (Test-Path -LiteralPath $mf) {
        $m = (Get-Content -LiteralPath $mf | Where-Object { $_ -like 'original_mainClass=*' } | Select-Object -First 1)
        if ($m) { $prevMain = $m.Substring('original_mainClass='.Length) }
    }

    $cp = @($o.classPath)
    if ($cp -notcontains $script:TrainerJar) { $cp = $cp + $script:TrainerJar }   # END of the list
    $o.classPath = [string[]]$cp
    $o.mainClass = $script:TrainerMain
    Write-LauncherJson $dir $o

    $after = Sha $jsonPath
    @(
        'Meganoid Trainer v1 install manifest'
        "installed=$(Get-Date -Format s)"
        "original_mainClass=$prevMain"
        "Meganoid.jar_sha256=$($script:GameJarSha256)"
        "Meganoid.json_sha256_before=$before"
        "Meganoid.json_sha256_after=$after"
        "MeganoidTrainer.jar_sha256=$(Sha (Join-Path $dir $script:TrainerJar))"
        'files: MeganoidTrainer.jar, MeganoidTrainer\, app\Meganoid.json (classPath entry + mainClass), app\Meganoid.json.orig'
    ) | Set-Content -LiteralPath $mf -Encoding ascii

    Write-Host ''
    Write-Host 'Installed. Start the game as usual (GOG Galaxy or Meganoid.exe). Press F9 in the game for the trainer menu.'
    exit 0
} catch {
    Write-Host ''
    Write-Host "NOT INSTALLED: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
