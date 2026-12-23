# ScourgeBringer Vietnamese pack - installer (Windows PowerShell 5.1+)
# Replaces the IT localization catalog and the baked UI atlases
# (common_2.xnb, common_3.xnb, feedback.xnb). Originals are kept as *.VANILLA.
[CmdletBinding()]
param(
    [string]$GameDir = '',
    [switch]$Force,
    [switch]$NoSettings
)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
. (Join-Path $here 'common.ps1')

function Get-Field($Object, [string]$Name) {
    if ($null -eq $Object) { return '' }
    $prop = $Object.PSObject.Properties[$Name]
    if ($null -eq $prop -or $null -eq $prop.Value) { return '' }
    return [string]$prop.Value
}

$metaFile = Join-Path $here 'patch.json'
if (-not (Test-Path -LiteralPath $metaFile)) { Fail 'patch.json is missing from the pack.' }
$meta = Get-Content -LiteralPath $metaFile -Raw | ConvertFrom-Json

$payload = Join-Path $here 'payload\IT'
if (-not (Test-Path -LiteralPath $payload)) { Fail 'payload\IT is missing from the pack.' }
$payloadHash = Get-Sha256 $payload
if ((Get-Field $meta 'patched_sha256') -and $payloadHash -ne (Get-Field $meta 'patched_sha256')) {
    Fail 'payload\IT does not match patch.json. The pack is damaged or incomplete.'
}

$game = Find-ScourgeBringerDir $GameDir
if (-not $game) {
    Fail 'ScourgeBringer folder not found. Pass it explicitly, for example: powershell -ExecutionPolicy Bypass -File install.ps1 -GameDir "D:\EpicGames\Scourgebringer"'
}
Write-Host ('Game folder: ' + $game)
Assert-GameNotRunning $game

$loc = Join-Path $game 'Content\Localizations'
$itTarget = Join-Path $loc ([string]$meta.slot)
$itBackup = Join-Path $loc ([string]$meta.slot + '.VANILLA')
$manifest = Join-Path $loc 'ScourgeBringerVI.install.json'
$oldRecord = $null
if (Test-Path -LiteralPath $manifest) {
    try { $oldRecord = Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json } catch { $oldRecord = $null }
}

if (-not (Test-Path -LiteralPath $itTarget)) {
    Fail ('The game has no ' + $meta.slot + ' localization file. Verify the game files from Epic/Steam/GOG and try again.')
}

# Describe every file owned by the pack: the catalog plus the baked atlases.
$targets = @()
$targets += @{
    Id = 'IT'; Label = ('localization file (' + $meta.slot + ')'); Prefix = ''
    Target = $itTarget; Backup = $itBackup
    Payload = $payload; PayloadHash = $payloadHash
    ExpectedVanilla = (Get-Field $meta 'vanilla_sha256')
    ExpectedPatched = (Get-Field $meta 'patched_sha256')
    PreviousInstalled = (Get-Field $oldRecord 'installed_sha256')
    PreviousOriginal = (Get-Field $oldRecord 'original_sha256')
}
foreach ($a in @(
    @{ Id = 'common2'; File = 'common_2.xnb'; Label = 'UI atlas (common_2.xnb)' },
    @{ Id = 'common3'; File = 'common_3.xnb'; Label = 'controls atlas (common_3.xnb)' },
    @{ Id = 'feedback'; File = 'feedback.xnb'; Label = 'feedback atlas (feedback.xnb)' }
)) {
    $pPath = Join-Path $here ('payload\' + $a.File)
    if (-not (Test-Path -LiteralPath $pPath)) { Fail ('payload\' + $a.File + ' is missing from the pack.') }
    $pH = Get-Sha256 $pPath
    $expPatched = Get-Field $meta ($a.Id + '_patched_sha256')
    if ($expPatched -and $pH -ne $expPatched) {
        Fail ('payload\' + $a.File + ' does not match patch.json. The pack is damaged or incomplete.')
    }
    $tPath = Join-Path $game ('Content\' + $a.File)
    if (-not (Test-Path -LiteralPath $tPath)) {
        Fail ('Content\' + $a.File + ' is missing. Verify the game files from Epic/Steam/GOG and try again.')
    }
    $targets += @{
        Id = $a.Id; Label = $a.Label; Prefix = ($a.Id + '_')
        Target = $tPath; Backup = ($tPath + '.VANILLA')
        Payload = $pPath; PayloadHash = $pH
        ExpectedVanilla = (Get-Field $meta ($a.Id + '_vanilla_sha256'))
        ExpectedPatched = $expPatched
        PreviousInstalled = (Get-Field $oldRecord ($a.Id + '_installed_sha256'))
        PreviousOriginal = (Get-Field $oldRecord ($a.Id + '_original_sha256'))
    }
}

# Preflight every file before writing anything.
$plan = @()
foreach ($t in $targets) {
    $tHash = Get-Sha256 $t.Target
    $hasBackup = Test-Path -LiteralPath $t.Backup
    $bHash = ''
    if ($hasBackup) { $bHash = Get-Sha256 $t.Backup }

    if ($tHash -eq $t.PayloadHash) {
        $origHash = ''
        if ($hasBackup) {
            if ($t.ExpectedVanilla -and $bHash -ne $t.ExpectedVanilla -and -not $Force) {
                Fail ($t.Label + ' backup (' + $t.Backup + ') does not match the expected original file. Restore the backup or verify the game files first.')
            }
            $origHash = $bHash
        } elseif ($t.PreviousOriginal) { $origHash = $t.PreviousOriginal }
        elseif ($t.ExpectedVanilla) { $origHash = $t.ExpectedVanilla }
        $plan += @{ Target = $t; Action = 'already'; OriginalHash = $origHash; BackupExisted = $hasBackup }
        continue
    }

    $isVanilla = $t.ExpectedVanilla -and ($tHash -eq $t.ExpectedVanilla)
    $isPrevious = $t.PreviousInstalled -and ($tHash -eq $t.PreviousInstalled)
    $backupIsVanilla = $hasBackup -and $t.ExpectedVanilla -and ($bHash -eq $t.ExpectedVanilla)
    if (-not ($isVanilla -or $isPrevious -or $backupIsVanilla -or $Force)) {
        Fail ($t.Label + ' is not the expected original (SHA-256 ' + $tHash + '). ' +
              'Nothing was changed. Use -Force only if you want to replace it anyway.')
    }
    if ($hasBackup) {
        if ($bHash -eq $t.PayloadHash) {
            Fail ($t.Label + ' backup already contains the Vietnamese file. Restore the game files from Epic/Steam/GOG first.')
        }
        if ($t.ExpectedVanilla -and $bHash -ne $t.ExpectedVanilla -and -not $Force) {
            if (-not ($t.PreviousOriginal -and $bHash -eq $t.PreviousOriginal)) {
                Fail ($t.Label + ' backup (' + $t.Backup + ') does not match the expected original file. Restore the backup or verify the game files first.')
            }
        }
        $origHash = $bHash
    } else {
        if ($isVanilla) { $origHash = $tHash }
        elseif ($t.PreviousOriginal) { $origHash = $t.PreviousOriginal }
        elseif ($t.ExpectedVanilla -and -not $Force) {
            Fail ($t.Label + ' is a modified file with no backup. Verify the game files from Epic/Steam/GOG first.')
        } else { $origHash = $tHash }
    }
    $plan += @{ Target = $t; Action = 'install'; OriginalHash = $origHash; BackupExisted = $hasBackup }
}

# Apply the plan.
foreach ($step in $plan) {
    $t = $step.Target
    if ($step.Action -eq 'install') {
        if (-not $step.BackupExisted) {
            Copy-Item -LiteralPath $t.Target -Destination $t.Backup
            Write-Host ('Backup: ' + $t.Backup)
        }
        Copy-Item -LiteralPath $t.Payload -Destination $t.Target -Force
        $newHash = Get-Sha256 $t.Target
        if ($newHash -ne $t.PayloadHash) {
            Fail ('Verification failed after writing ' + $t.Label + '. Run Uninstall.bat to restore the backup.')
        }
        Write-Host ('Installed: ' + $t.Label)
    } else {
        Write-Host ($t.Label + ' is already installed.')
    }
}

# Activate Vietnamese and switch to the High definition font, which contains all
# Vietnamese glyphs. The original settings.ini is kept for the uninstaller.
$settingsPath = ''
$settingsBackup = ''
$settingsOriginalLanguage = ''
$settingsOriginalHdFont = ''
if (-not $NoSettings) { $settingsPath = Find-GameSettings }
if ($settingsPath) {
    $settingsBackup = $settingsPath + '.ScourgeBringerVI.VANILLA'
    $settingsText = [IO.File]::ReadAllText($settingsPath)
    $settingsOriginalLanguage = Get-IniValue $settingsText 'Language'
    $settingsOriginalHdFont = Get-IniValue $settingsText 'HDFont'
    if (-not (Test-Path -LiteralPath $settingsBackup)) {
        Copy-Item -LiteralPath $settingsPath -Destination $settingsBackup
        Write-Host ('Settings backup: ' + $settingsBackup)
    } else {
        # On reinstall/upgrade, preserve the true original values from the .VANILLA backup.
        $origText = [IO.File]::ReadAllText($settingsBackup)
        $settingsOriginalLanguage = Get-IniValue $origText 'Language'
        $settingsOriginalHdFont = Get-IniValue $origText 'HDFont'
    }
    $newSettings = Set-IniValue (Set-IniValue $settingsText 'Language' $meta.slot) 'HDFont' 'True'
    if ($newSettings -ne $settingsText) {
        [IO.File]::WriteAllText($settingsPath, $newSettings, (New-Object System.Text.UTF8Encoding($false)))
        Write-Host 'Set Language=IT (Vietnamese) and HDFont=True in settings.ini.'
    }
} elseif ($NoSettings) {
    Write-Host 'Skipped settings.ini (-NoSettings). Select Vietnamese and High definition in the game options.'
} else {
    Write-Host 'NOTE: settings.ini was not found. After the first game launch, choose Settings > Language > Vietnamese and set Text rendering to High definition.' -ForegroundColor Yellow
}

# Write the install record for the uninstaller.
$record = [ordered]@{
    pack = 'ScourgeBringer-Vietnamese-v1'
    installed_at = (Get-Date).ToString('s')
    slot = [string]$meta.slot
}
for ($i = 0; $i -lt $plan.Count; $i++) {
    $step = $plan[$i]
    $t = $step.Target
    if ($t.Prefix) {
        $record[$t.Prefix + 'target'] = $t.Target
        $record[$t.Prefix + 'backup'] = $t.Backup
        $record[$t.Prefix + 'original_sha256'] = $step.OriginalHash
        $record[$t.Prefix + 'installed_sha256'] = $t.PayloadHash
    } else {
        $record['target'] = $t.Target
        $record['backup'] = $t.Backup
        $record['original_sha256'] = $step.OriginalHash
        $record['installed_sha256'] = $t.PayloadHash
    }
}
$record['settings_path'] = $settingsPath
$record['settings_backup'] = $settingsBackup
$record['settings_original_language'] = $settingsOriginalLanguage
$record['settings_original_hdfont'] = $settingsOriginalHdFont
$json = $record | ConvertTo-Json
[IO.File]::WriteAllText($manifest, $json, (New-Object System.Text.UTF8Encoding($false)))

Write-Host ''
Write-Host 'Done. Vietnamese was installed in the Italian language slot.' -ForegroundColor Green
Write-Host 'The baked menu, controls and feedback overlay atlases were translated too.'
Write-Host 'Keep Text rendering on "High definition" for full diacritic coverage.'
Write-Host 'Run Uninstall.bat to restore the original files and settings.'
