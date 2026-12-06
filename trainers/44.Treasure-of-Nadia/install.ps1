param([string]$GameDir = '')
# Treasure of Nadia Trainer v1 installer. Adds www\js\plugins\DrakeTrainer.js (+ .ini) and one line in www\js\plugins.js
# (through plugins-merge.ps1). Game.exe, package.json, www\data, www\img and every other game file are never touched.
. (Join-Path $PSScriptRoot 'common.ps1')
try {
    $dir = Find-GameDir $GameDir
    Write-Host "Game folder: $dir"
    Assert-GameBuild $dir
    Pl-AssertGameNotRunning $dir

    $payload = Join-Path $PSScriptRoot "payload\$($script:PluginFile)"
    if (-not (Test-Path -LiteralPath $payload)) { throw "payload\$($script:PluginFile) is missing from the pack." }
    $plug = Join-Path $dir 'www\js\plugins'
    if (-not (Test-Path -LiteralPath $plug)) { throw "www\js\plugins was not found in the game folder." }

    $pl = Pl-Path $dir
    $before = Sha $pl
    [void](Pl-State $dir)               # refuses a plugins.js it does not know, before anything is copied

    # Copy files first, edit plugins.js last, so a failure never leaves a list that points to a missing plugin.
    Copy-Item -LiteralPath $payload -Destination (Join-Path $plug $script:PluginFile) -Force
    $ini = Join-Path $plug 'DrakeTrainer.ini'
    if (-not (Test-Path -LiteralPath $ini)) { Copy-Item -LiteralPath (Join-Path $PSScriptRoot 'payload\DrakeTrainer.ini') -Destination $ini }

    $st = Pl-SetPack $dir 'trainer' $true
    $after = Sha $pl
    @(
        'Treasure of Nadia Trainer v1 install manifest'
        "installed=$(Get-Date -Format s)"
        "System.json_versionId=$($script:VersionId)"
        "rpg_core.js_sha256=$($script:CoreSha256)"
        "plugins.js_sha256_before=$before"
        "plugins.js_sha256_after=$after"
        "plugin_order=$($st.Order)"
        "DrakeTrainer.js_sha256=$(Sha (Join-Path $plug $script:PluginFile))"
        'files: www\js\plugins\DrakeTrainer.js, www\js\plugins\DrakeTrainer.ini, www\js\plugins.js (one line), www\js\plugins.js.orig'
    ) | Set-Content -LiteralPath (Join-Path $dir $script:ManifestName) -Encoding ascii

    Write-Host ''
    Write-Host 'Installed. Start the game as usual (GOG Galaxy or Game.exe). Press F1 in the game for the trainer menu.'
    exit 0
} catch {
    Write-Host ''
    Write-Host "NOT INSTALLED: $($_.Exception.Message)" -ForegroundColor Red
    exit 1
}
