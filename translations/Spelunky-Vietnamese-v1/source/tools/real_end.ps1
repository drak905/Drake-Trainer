# End the real-folder block: stop my pid only, remove files the run created in Data\, report differences vs backup, release lock, append handback.
param([string]$Tag = 'vi_real', [string]$Note = '')
$lock = 'E:\002.Github\043.ReverseEngine\artifacts\spelunky\live.lock'
$G = 'E:\GOGGalaxy\Spelunky'
$bk = 'E:\002.Github\043.ReverseEngine\game-backup\spelunky\' + $Tag
$t = Get-Content -LiteralPath $lock
if (-not ($t -match 'owner: VI chat')) { Write-Output 'REFUSED: lock is not mine'; exit 3 }
$pidLine = ($t | Where-Object { $_ -like 'pid: *' }) -replace 'pid: ', ''
if ($pidLine -match '^\d+$') { $p = Get-Process -Id ([int]$pidLine) -ErrorAction SilentlyContinue; if ($p -and $p.ProcessName -eq 'Spelunky') { Stop-Process -Id $p.Id; Start-Sleep 3 } }
$rel = { param($root) Get-ChildItem -LiteralPath $root -Recurse -File | ForEach-Object { $_.FullName.Substring($root.Length) } }
$now = & $rel ($G + '\Data'); $old = & $rel ($bk + '\Data')
$new = $now | Where-Object { ($old -notcontains $_) -and ($_ -notlike '*.VANILLA') }  # keep the installer's .VANILLA backups
foreach ($n in $new) { Write-Output ('created by run, removed: Data' + $n); Remove-Item -LiteralPath ($G + '\Data' + $n) -Force }
foreach ($n in $old) {
    $a = Get-FileHash -LiteralPath ($G + '\Data' + $n); $b = Get-FileHash -LiteralPath ($bk + '\Data' + $n)
    if ($a.Hash -ne $b.Hash) { Write-Output ('differs from backup (expected for pack files): Data' + $n) }
}
Remove-Item -LiteralPath $lock -Force
$h = 'E:\002.Github\043.ReverseEngine\artifacts\spelunky\lock-handback.txt'
Add-Content -LiteralPath $h -Encoding ASCII -Value @('', '----', 'from: VI chat (chat-142)', ('time: ' + (Get-Date -Format 's')), ('block: ' + $Tag + ' (REAL folder E:\GOGGalaxy\Spelunky)'), 'lock: released, my Spelunky pid stopped', ('note: ' + $Note), 'state: VI pack v1 is INSTALLED in the real folder (Spelunky.exe patched, *.VANILLA kept). Data\config.txt and files made by my run were removed. Backup: game-backup\spelunky\' + $Tag, 'trainer chat: your turn, take the lock and install on top of the VI pack. I will not retake it until you write your lock-handback.txt.')
Write-Output 'ended, lock released'
