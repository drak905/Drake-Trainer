# Start the VI scratch copy of Spelunky under the shared live.lock. Reads and takes the lock in this ONE command.
# usage: live_start.ps1 -Tag vi_v0 -Minutes 20 [-Dir E:\scratch\spelunky-vi]
param([string]$Tag = 'vi', [int]$Minutes = 20, [string]$Dir = 'E:\scratch\spelunky-vi')
$lock = 'E:\002.Github\043.ReverseEngine\artifacts\spelunky\live.lock'
if (Test-Path -LiteralPath $lock) { Write-Output ('REFUSED: lock held: ' + ((Get-Content -LiteralPath $lock) -join ' | ')); exit 3 }
if (Get-Process -Name Spelunky -ErrorAction SilentlyContinue) { Write-Output 'REFUSED: a Spelunky process is already running'; exit 4 }
$stamp = Get-Date -Format 's'
Set-Content -LiteralPath $lock -Encoding ASCII -Value @('owner: VI chat (chat-142)', ('started: ' + $stamp), ('planned_minutes: ' + $Minutes), ('folder: ' + $Dir), ('note: ' + $Tag), 'pid: pending')
# save state of the folder we run in (scratch: config.txt and spelunky_save.* are created by the game)
$bk = 'E:\scratch\spelunky-vi-saves\' + $Tag
New-Item -ItemType Directory -Force $bk | Out-Null
foreach ($n in 'config.txt', 'spelunky_save.sav') {
    $p = Join-Path $Dir ('Data\' + $n)
    if (Test-Path -LiteralPath $p) { Copy-Item -LiteralPath $p -Destination (Join-Path $bk $n) -Force } else { Set-Content -LiteralPath (Join-Path $bk ($n + '.absent')) -Value 'absent before' }
}
$proc = Start-Process -FilePath (Join-Path $Dir 'Spelunky.exe') -WorkingDirectory $Dir -PassThru
Set-Content -LiteralPath (Join-Path $bk 'pid.txt') -Value $proc.Id
(Get-Content -LiteralPath $lock) -replace 'pid: pending', ('pid: ' + $proc.Id) | Set-Content -LiteralPath $lock -Encoding ASCII
Write-Output ('STARTED pid ' + $proc.Id)
