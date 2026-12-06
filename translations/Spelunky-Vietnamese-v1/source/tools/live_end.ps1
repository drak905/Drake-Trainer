# End my live block: stop MY pid only, restore saves of the scratch folder as before the block, release the lock, write lock-handback.txt.
# usage: live_end.ps1 -Tag vi_v0 [-Dir E:\scratch\spelunky-vi] -Note "text"
param([string]$Tag = 'vi', [string]$Dir = 'E:\scratch\spelunky-vi', [string]$Note = '')
$bk = 'E:\scratch\spelunky-vi-saves\' + $Tag
$lock = 'E:\002.Github\043.ReverseEngine\artifacts\spelunky\live.lock'
$mypid = [int](Get-Content -LiteralPath (Join-Path $bk 'pid.txt'))
$p = Get-Process -Id $mypid -ErrorAction SilentlyContinue
if ($p -and $p.ProcessName -eq 'Spelunky') { Stop-Process -Id $mypid -Force; Start-Sleep 2 }
foreach ($n in 'config.txt', 'spelunky_save.sav') {
    $t = Join-Path $Dir ('Data\' + $n)
    if (Test-Path -LiteralPath (Join-Path $bk ($n + '.absent'))) { Remove-Item -Path ((Join-Path $Dir 'Data\') + [IO.Path]::GetFileNameWithoutExtension($n) + '.*') -Exclude 'config.txt' -Force -ErrorAction SilentlyContinue }
    elseif (Test-Path -LiteralPath (Join-Path $bk $n)) { Copy-Item -LiteralPath (Join-Path $bk $n) -Destination $t -Force }
}
if ((Test-Path -LiteralPath $lock) -and ((Get-Content -LiteralPath $lock) -match 'VI chat')) { Remove-Item -LiteralPath $lock -Force }
Add-Content -LiteralPath 'E:\002.Github\043.ReverseEngine\artifacts\spelunky\lock-handback.txt' -Encoding ASCII -Value @('', '----',
    'from: VI chat (chat-142)', ('time: ' + (Get-Date -Format 's')), ('block: ' + $Tag), 'lock: released, my Spelunky pid stopped',
    ('folder used: ' + $Dir + ' (scratch). Real game folder not touched in this block.'), ('note: ' + $Note),
    'trainer chat: your turn, take the lock. I will not retake it until you write your lock-handback.txt.')
Write-Output ('ended ' + $Tag + ', lock released')


