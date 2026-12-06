param([string]$GameDir = '')
# Space Grunts 2 Trainer v1 installer. Edits only config.json (by JSON parse, through config-merge.ps1) and adds
# SpaceGrunts2Trainer.jar + SpaceGrunts2Trainer\. spacegrunts2.exe, spacegrunts2.dat and jre\ are never touched.
. (Join-Path $PSScriptRoot 'common.ps1')
try {
    $dir = Find-GameDir $GameDir
    Write-Host "Game folder: $dir"
    Assert-GameBuild $dir
    Assert-GameNotRunning $dir

    $payloadJar = Join-Path $PSScriptRoot "payload\$($script:SgTrainerJar)"
    if (-not (Test-Path -LiteralPath $payloadJar)) { throw "payload\$($script:SgTrainerJar) is missing from the pack." }

    $cfg = Sg-ConfigPath $dir
    $before = Sha $cfg
    [void](Sg-ReadConfig $dir)          # refuses a config.json it does not know, before anything is copied

    # Copy files first, edit config.json last, so a failure never leaves a config that points to a missing jar.
    Copy-Item -LiteralPath $payloadJar -Destination (Join-Path $dir $script:SgTrainerJar) -Force
    $td = Join-Path $dir $script:TrainerDir
    New-Item -ItemType Directory -Force $td | Out-Null
    $ini = Join-Path $td 'spacegrunts2_trainer.ini'
    if (-not (Test-Path -LiteralPath $ini)) { Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'payload\SpaceGrunts2Trainer\spacegrunts2_trainer.ini') -Destination $ini }

    $st = Sg-SetPack $dir 'trainer' $true
    $after = Sha $cfg
    @(
        'Space Grunts 2 Trainer v1 install manifest'
        "installed=$(Get-Date -Format s)"
        "spacegrunts2.dat_sha256=$($script:GameDatSha256)"
        "config.json_sha256_before=$before"
        "config.json_sha256_after=$after"
        "classPath=$($st.ClassPath)"
        "mainClass=$($st.MainClass)"
        "SpaceGrunts2Trainer.jar_sha256=$(Sha (Join-Path $dir $script:SgTrainerJar))"
        'files: SpaceGrunts2Trainer.jar, SpaceGrunts2Trainer\, config.json (classPath entry + mainClass), config.json.orig'
    ) | Set-Content -LiteralPath (Join-Path $dir $script:ManifestName) -Encoding ascii

    Write-Host ''
    Write-Host 'Installed. Start the game as usual (GOG Galaxy or spacegrunts2.exe). Press F9 in the game for the trainer menu.'
    exit 0
} catch {
    Write-Host ''
    Write-Host "NOT INSTALLED: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
