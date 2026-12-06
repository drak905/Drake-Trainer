# Sandbox test of Spelunky-Vietnamese-v1 install / uninstall. Never starts the real game.
param([string]$Pack = 'E:\002.Github\043.ReverseEngine\portable-patch\Spelunky-Vietnamese-v1',
      [string]$Box = 'E:\scratch\spelunky-inst')
$ErrorActionPreference = 'Stop'
$G = 'E:\GOGGalaxy\Spelunky'
$fail = 0
function Sha($p) { (Get-FileHash -Algorithm SHA256 -LiteralPath $p).Hash.ToUpper() }
function Check($cond, $msg) { if ($cond) { Write-Host ('PASS ' + $msg) } else { Write-Host ('FAIL ' + $msg) -ForegroundColor Red; $script:fail++ } }
$P = Get-Content -LiteralPath (Join-Path $Pack 'payload\patch.json') -Raw | ConvertFrom-Json
function NewBox($dir) {
    if (Test-Path $dir) { Remove-Item $dir -Recurse -Force }
    New-Item -ItemType Directory -Force -Path (Join-Path $dir 'Data\Textures'), (Join-Path $dir 'Data\Localization') | Out-Null
    # vanilla source = backup taken before the real-folder install (the real folder now has the pack installed)
    $VB = 'E:\002.Github\043.ReverseEngine\game-backup\spelunky\vi_real'
    Copy-Item "$VB\Spelunky.exe" $dir
    Copy-Item "$VB\Data\Textures\*" (Join-Path $dir 'Data\Textures')
    Copy-Item "$VB\Data\Localization\*" (Join-Path $dir 'Data\Localization')
}
function Run($script, $dir) {
    $out = & powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $Pack $script) -GameDir $dir 2>&1
    return @{ code = $LASTEXITCODE; text = ($out -join "`n") }
}
function IsVanilla($dir) {
    $T = "$dir\Data\Textures"
    return ((Sha "$dir\Spelunky.exe") -eq $P.vanilla.exe) -and ((Sha "$T\alltex.wad.wix") -eq $P.vanilla.wix) -and ((Sha "$dir\Data\Localization\italian.pct") -eq $P.vanilla.italian) `
        -and ((Sha "$T\fontmain.fnt") -eq $P.vanilla.fontmain) -and ((Sha "$T\fonthud.fnt") -eq $P.vanilla.fonthud) -and ((Sha "$T\fontkid.fnt") -eq $P.vanilla.fontkid) `
        -and ((Get-Item "$T\alltex.wad").Length -eq $P.wadVanillaLength) -and (-not (Get-ChildItem $dir -Recurse -Filter '*.VANILLA'))
}
function IsOurs($dir) {
    $T = "$dir\Data\Textures"
    return ((Sha "$dir\Spelunky.exe") -eq $P.patched.exe) -and ((Sha "$T\alltex.wad.wix") -eq $P.patched.wix) -and ((Sha "$dir\Data\Localization\italian.pct") -eq $P.patched.italian) `
        -and ((Sha "$T\fontmain.fnt") -eq $P.patched.fontmain) -and ((Sha "$T\fonthud.fnt") -eq $P.patched.fonthud) -and ((Sha "$T\fontkid.fnt") -eq $P.patched.fontkid) `
        -and ((Get-Item "$T\alltex.wad").Length -eq $P.wadFullLength)
}
function TrainerOn($dir) { Set-Content "$dir\dinput8.dll" 'dummy trainer dll'; Set-Content "$dir\SpelunkyTrainer.ini" 'dummy ini' }
function TrainerOff($dir) { Remove-Item "$dir\dinput8.dll", "$dir\SpelunkyTrainer.ini" -Force }
function TrainerHere($dir) { (Test-Path "$dir\dinput8.dll") -and ((Get-Content "$dir\dinput8.dll") -eq 'dummy trainer dll') -and ((Get-Content "$dir\SpelunkyTrainer.ini") -eq 'dummy ini') }

# 1. VI alone
NewBox $Box
Check (IsVanilla $Box) 'sandbox copy is vanilla'
$r = Run 'install.ps1' $Box; Check ($r.code -eq 0) 'install exit 0'; Check (IsOurs $Box) 'after install: every file is ours'
$r = Run 'install.ps1' $Box; Check ($r.code -eq 0) 'second install exit 0'; Check (IsOurs $Box) 'after reinstall: still ours, wad not appended twice'
$r = Run 'uninstall.ps1' $Box; Check ($r.code -eq 0) 'uninstall exit 0'; Check (IsVanilla $Box) 'after uninstall: vanilla bytes back, no .VANILLA left'
$r = Run 'uninstall.ps1' $Box; Check (($r.code -eq 0) -and (IsVanilla $Box)) 'uninstall on vanilla folder changes nothing'

# 2. trainer first, then VI; uninstall VI first
TrainerOn $Box
$r = Run 'install.ps1' $Box; Check (($r.code -eq 0) -and (IsOurs $Box) -and (TrainerHere $Box)) 'T then V: installed, trainer files untouched'
$r = Run 'uninstall.ps1' $Box; Check (($r.code -eq 0) -and (TrainerHere $Box)) 'T then V: uninstall V first, trainer files still there'
TrainerOff $Box; Check (IsVanilla $Box) 'T then V: after removing trainer, folder is vanilla'

# 3. VI first, then trainer; uninstall trainer first
$r = Run 'install.ps1' $Box; TrainerOn $Box
Check ((IsOurs $Box) -and (TrainerHere $Box)) 'V then T: both present'
TrainerOff $Box; Check (IsOurs $Box) 'V then T: remove trainer first, VI still installed'
$r = Run 'uninstall.ps1' $Box; Check (($r.code -eq 0) -and (IsVanilla $Box)) 'V then T: uninstall V last, vanilla'

# 4. wrong exe (one byte appended) -> refused, nothing written
NewBox $Box
[IO.File]::WriteAllBytes("$Box\Spelunky.exe", ([IO.File]::ReadAllBytes("$Box\Spelunky.exe") + [byte[]](0)))
$before = Sha "$Box\Data\Textures\alltex.wad.wix"
$r = Run 'install.ps1' $Box
Check ($r.code -ne 0 -and $r.text -match 'Unsupported Spelunky.exe') 'wrong exe: refused'
Check (((Sha "$Box\Data\Textures\alltex.wad.wix") -eq $before) -and ((Get-Item "$Box\Data\Textures\alltex.wad").Length -eq $P.wadVanillaLength) -and (-not (Get-ChildItem $Box -Recurse -Filter '*.VANILLA'))) 'wrong exe: nothing changed'

# 5. wrong folder
$r = Run 'install.ps1' 'E:\scratch\no-such-spelunky'
Check ($r.code -ne 0 -and $r.text -match 'folder not found') 'wrong folder: refused'

# 6. interrupted install (extra bytes after the vanilla wad, file ours not yet written) -> cut and redo
NewBox $Box
$fs = [IO.File]::Open("$Box\Data\Textures\alltex.wad", 'Append'); $fs.Write([byte[]](1, 2, 3, 4, 5), 0, 5); $fs.Dispose()
$r = Run 'install.ps1' $Box; Check (($r.code -eq 0) -and (IsOurs $Box)) 'interrupted wad: install repairs it'
$r = Run 'uninstall.ps1' $Box; Check (($r.code -eq 0) -and (IsVanilla $Box)) 'interrupted wad: uninstall back to vanilla'

# 7. refuse while running: a harmless program named Spelunky.exe in a small folder
$run = 'E:\scratch\spelunky-run'
if (Test-Path $run) { Remove-Item $run -Recurse -Force }
New-Item -ItemType Directory -Force -Path "$run\Data\Textures" | Out-Null
Copy-Item "$env:SystemRoot\System32\ping.exe" "$run\Spelunky.exe"; Set-Content "$run\Data\Textures\alltex.wad" 'x'
$pr = Start-Process "$run\Spelunky.exe" -ArgumentList '-t 127.0.0.1' -WindowStyle Hidden -PassThru
Start-Sleep 1
$r = Run 'install.ps1' $run
Check ($r.code -ne 0 -and $r.text -match 'is running') 'running game: install refused'
$r = Run 'uninstall.ps1' $run
Check ($r.code -ne 0 -and $r.text -match 'is running') 'running game: uninstall refused'
Stop-Process -Id $pr.Id -Force; Start-Sleep 2
Remove-Item $run -Recurse -Force

# 8. Italian slot is the one replaced: other languages untouched
NewBox $Box; $r = Run 'install.ps1' $Box
$same = $true
foreach ($f in 'strings.pct', 'french.pct', 'german.pct', 'spanish.pct') { if ((Sha "$Box\Data\Localization\$f") -ne (Sha "$G\Data\Localization\$f")) { $same = $false } }
Check $same 'other four languages unchanged after install'
$r = Run 'uninstall.ps1' $Box
Remove-Item $Box -Recurse -Force
Write-Host ('FAILURES: ' + $fail)
exit $fail

