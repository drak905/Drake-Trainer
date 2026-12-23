# Automated installer/uninstaller/upgrade test on scratch copies (never touches real game or save).
$ErrorActionPreference = 'Stop'
$root = 'D:\Developer\ScourgeBringer-Vietnamese'
$pack = Join-Path $root 'dist\ScourgeBringer-Vietnamese-v1'
$tmp = Join-Path $root 'work\tdd-installer-test'
if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp }
New-Item -ItemType Directory -Path "$tmp\game\Content\Localizations" -Force | Out-Null
New-Item -ItemType Directory -Path "$tmp\profile\AppData\LocalLow\Flying Oak Games\ScourgeBringer" -Force | Out-Null

# Dummy exe + real vanilla content files + real original settings.ini
[IO.File]::WriteAllBytes("$tmp\game\ScourgeBringer.exe", [byte[]](0x4D, 0x5A))
Copy-Item "$root\work\scratch-IT.original" "$tmp\game\Content\Localizations\IT"
Copy-Item "$root\work\real-common_2.original.xnb" "$tmp\game\Content\common_2.xnb"
Copy-Item "$root\work\real-common_3.original.xnb" "$tmp\game\Content\common_3.xnb"
Copy-Item "$root\work\real-feedback.original.xnb" "$tmp\game\Content\feedback.xnb"
$settingsPath = "$tmp\profile\AppData\LocalLow\Flying Oak Games\ScourgeBringer\settings.ini"
Copy-Item "$root\work\settings.ini.original" $settingsPath

$origHashes = @{
    IT = (Get-FileHash -Algorithm SHA256 "$tmp\game\Content\Localizations\IT").Hash
    c2 = (Get-FileHash -Algorithm SHA256 "$tmp\game\Content\common_2.xnb").Hash
    c3 = (Get-FileHash -Algorithm SHA256 "$tmp\game\Content\common_3.xnb").Hash
    fb = (Get-FileHash -Algorithm SHA256 "$tmp\game\Content\feedback.xnb").Hash
    ini = (Get-FileHash -Algorithm SHA256 $settingsPath).Hash
}

$passed = 0; $failed = 0
function Check([string]$Name, [bool]$Ok, [string]$Detail = '') {
    if ($Ok) { $script:passed++; Write-Host "PASS  $Name" }
    else { $script:failed++; Write-Host "FAIL  $Name -- $Detail" }
}

$oldProfile = $env:USERPROFILE
$oldGameEnv = $env:SCOURGEBRINGER_DIR
try {
    $env:USERPROFILE = "$tmp\profile"

    # Test 1: SCOURGEBRINGER_DIR env var detection (no -GameDir passed)
    $env:SCOURGEBRINGER_DIR = "$tmp\game"
    $envOut = ''
    $envTestOk = $false
    try {
        $envOut = (powershell -NoProfile -ExecutionPolicy Bypass -File "$pack\install.ps1" 2>&1 | Out-String)
        $expectedLine = 'Game folder: ' + (Resolve-Path "$tmp\game").Path
        $envTestOk = ($LASTEXITCODE -eq 0) -and $envOut.Contains($expectedLine)
        Write-Host $envOut
    } catch { $envTestOk = $false }
    Check 'install detects EXACT scratch game via SCOURGEBRINGER_DIR env var' $envTestOk "exit=$LASTEXITCODE"
    if (-not $envTestOk) { throw 'Aborting remaining tests because SCOURGEBRINGER_DIR failed.' }

    # Test 2: Reinstall / upgrade over already-patched settings preserves ORIGINAL settings_original_language=EN, hdfont=False
    $manifest = "$tmp\game\Content\Localizations\ScourgeBringerVI.install.json"
    powershell -NoProfile -ExecutionPolicy Bypass -File "$pack\install.ps1" -GameDir "$tmp\game" | Out-Host
    $rec = Get-Content $manifest -Raw | ConvertFrom-Json
    Check 'reinstall/upgrade keeps settings_original_language=EN from .VANILLA' ($rec.settings_original_language -eq 'EN') "got '$($rec.settings_original_language)'"
    Check 'reinstall/upgrade keeps settings_original_hdfont=False from .VANILLA' ($rec.settings_original_hdfont -eq 'False') "got '$($rec.settings_original_hdfont)'"

    # Test 3: Uninstall restores all 4 files and settings.ini byte-exact and cleans backups
    powershell -NoProfile -ExecutionPolicy Bypass -File "$pack\uninstall.ps1" -GameDir "$tmp\game" | Out-Host
    Check 'uninstall restores IT byte-exact' ((Get-FileHash -Algorithm SHA256 "$tmp\game\Content\Localizations\IT").Hash -eq $origHashes.IT)
    Check 'uninstall restores common_2 byte-exact' ((Get-FileHash -Algorithm SHA256 "$tmp\game\Content\common_2.xnb").Hash -eq $origHashes.c2)
    Check 'uninstall restores common_3 byte-exact' ((Get-FileHash -Algorithm SHA256 "$tmp\game\Content\common_3.xnb").Hash -eq $origHashes.c3)
    Check 'uninstall restores feedback byte-exact' ((Get-FileHash -Algorithm SHA256 "$tmp\game\Content\feedback.xnb").Hash -eq $origHashes.fb)
    Check 'uninstall restores settings.ini byte-exact' ((Get-FileHash -Algorithm SHA256 $settingsPath).Hash -eq $origHashes.ini)
    Check 'uninstall removes manifest' (-not (Test-Path $manifest))
    Check 'uninstall removes settings backup' (-not (Test-Path "$settingsPath.ScourgeBringerVI.VANILLA"))
    Check 'uninstall removes .VANILLA backups' (
        -not (Test-Path "$tmp\game\Content\Localizations\IT.VANILLA") -and
        -not (Test-Path "$tmp\game\Content\common_2.xnb.VANILLA") -and
        -not (Test-Path "$tmp\game\Content\common_3.xnb.VANILLA") -and
        -not (Test-Path "$tmp\game\Content\feedback.xnb.VANILLA")
    )
} finally {
    $env:USERPROFILE = $oldProfile
    $env:SCOURGEBRINGER_DIR = $oldGameEnv
    if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp }
}

Write-Host "`nSummary: $passed passed, $failed failed"
if ($failed -gt 0) { exit 1 }
