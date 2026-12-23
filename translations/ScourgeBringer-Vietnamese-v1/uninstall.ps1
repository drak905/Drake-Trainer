# ScourgeBringer Vietnamese pack - uninstaller (Windows PowerShell 5.1+)
[CmdletBinding()]
param(
    [string]$GameDir = ''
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

$game = Find-ScourgeBringerDir $GameDir
if (-not $game) {
    Fail 'ScourgeBringer folder not found. Pass it explicitly with -GameDir.'
}
Write-Host ('Game folder: ' + $game)
Assert-GameNotRunning $game

$loc = Join-Path $game 'Content\Localizations'
$manifest = Join-Path $loc 'ScourgeBringerVI.install.json'
$record = $null
$manifestRead = $false
if (Test-Path -LiteralPath $manifest) {
    try { $record = Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json; $manifestRead = $true } catch { }
}

# Build the list of owned files: catalog plus atlases, using the install record when available.
$targets = @()
$itTarget = Join-Path $loc ([string]$meta.slot)
if (Get-Field $record 'target') { $itTarget = Get-Field $record 'target' }
$itBackup = (Join-Path $loc ([string]$meta.slot + '.VANILLA'))
if (Get-Field $record 'backup') { $itBackup = Get-Field $record 'backup' }
$itOriginal = Get-Field $record 'original_sha256'
if (-not $itOriginal) { $itOriginal = Get-Field $meta 'vanilla_sha256' }
$itInstalled = Get-Field $record 'installed_sha256'
if (-not $itInstalled) { $itInstalled = Get-Field $meta 'patched_sha256' }
$targets += @{
    Label = ('localization file (' + $meta.slot + ')')
    Target = $itTarget; Backup = $itBackup
    OriginalHash = $itOriginal; InstalledHash = $itInstalled
}
foreach ($a in @(
    @{ Id = 'common2'; File = 'common_2.xnb'; Label = 'UI atlas (common_2.xnb)' },
    @{ Id = 'common3'; File = 'common_3.xnb'; Label = 'controls atlas (common_3.xnb)' },
    @{ Id = 'feedback'; File = 'feedback.xnb'; Label = 'feedback atlas (feedback.xnb)' }
)) {
    $tPath = Join-Path $game ('Content\' + $a.File)
    $tBackup = ($tPath + '.VANILLA')
    $rTarget = Get-Field $record ($a.Id + '_target')
    if ($rTarget) { $tPath = $rTarget }
    $rBackup = Get-Field $record ($a.Id + '_backup')
    if ($rBackup) { $tBackup = $rBackup }
    $orig = Get-Field $record ($a.Id + '_original_sha256')
    if (-not $orig) { $orig = Get-Field $meta ($a.Id + '_vanilla_sha256') }
    $inst = Get-Field $record ($a.Id + '_installed_sha256')
    if (-not $inst) { $inst = Get-Field $meta ($a.Id + '_patched_sha256') }
    $targets += @{
        Label = $a.Label
        Target = $tPath; Backup = $tBackup
        OriginalHash = $orig; InstalledHash = $inst
    }
}

$notes = @()
foreach ($t in $targets) {
    if (-not (Test-Path -LiteralPath $t.Target)) {
        $notes += ($t.Label + ' is missing; the game files may have been verified or removed.')
        continue
    }
    $currentHash = Get-Sha256 $t.Target
    if ($t.OriginalHash -and ($currentHash -eq $t.OriginalHash)) {
        Write-Host ($t.Label + ' is already the original.')
        if (Test-Path -LiteralPath $t.Backup) { Remove-Item -LiteralPath $t.Backup -Force }
    } elseif ($t.InstalledHash -and ($currentHash -eq $t.InstalledHash)) {
        if (-not (Test-Path -LiteralPath $t.Backup)) {
            $notes += ('No backup was found for ' + $t.Label + '; use Epic/Steam/GOG Verify or Repair.')
            continue
        }
        Copy-Item -LiteralPath $t.Backup -Destination $t.Target -Force
        $restoredHash = Get-Sha256 $t.Target
        if ($t.OriginalHash -and ($restoredHash -ne $t.OriginalHash)) {
            Fail ('The restored ' + $t.Label + ' has SHA-256 ' + $restoredHash + ' instead of ' + $t.OriginalHash + '. The backup may be damaged.')
        }
        Remove-Item -LiteralPath $t.Backup -Force
        Write-Host ('Restored the original ' + $t.Label + '.')
    } else {
        $notes += ($t.Label + ' is not the file this pack installed; it was left unchanged.')
    }
}

# Restore settings.ini only if it still has the values written by the installer.
$settingsPath = Get-Field $record 'settings_path'
$settingsBackup = Get-Field $record 'settings_backup'
if (-not $manifestRead) {
    if (-not $settingsPath) { $settingsPath = Find-GameSettings }
    if (-not $settingsBackup -and $settingsPath) { $settingsBackup = $settingsPath + '.ScourgeBringerVI.VANILLA' }
}
if ($settingsBackup -and (Test-Path -LiteralPath $settingsBackup)) {
    $canRestore = $true
    if ($settingsPath -and (Test-Path -LiteralPath $settingsPath)) {
        $text = [IO.File]::ReadAllText($settingsPath)
        $language = Get-IniValue $text 'Language'
        $hdFont = Get-IniValue $text 'HDFont'
        if (($language -ne $meta.slot) -or ($hdFont -notmatch '^(?i)true$')) { $canRestore = $false }
    }
    if ($canRestore -and $settingsPath) {
        Copy-Item -LiteralPath $settingsBackup -Destination $settingsPath -Force
        Remove-Item -LiteralPath $settingsBackup -Force
        Write-Host 'Restored settings.ini (language and text rendering).'
    } else {
        $notes += 'settings.ini changed after the patch was installed, so it was left unchanged. Backup kept: ' + $settingsBackup
    }
}

if (Test-Path -LiteralPath $manifest) { Remove-Item -LiteralPath $manifest -Force }

Write-Host ''
foreach ($note in $notes) { Write-Host ('NOTE: ' + $note) -ForegroundColor Yellow }
if ($notes.Count) {
    Write-Host 'Uninstall finished with notes. Epic/Steam/GOG Verify or Repair can restore the rest.' -ForegroundColor Yellow
} else {
    Write-Host 'Uninstalled. The original game files and settings were restored.' -ForegroundColor Green
}
