# Real-folder step: read+take live.lock, back up Data\ and exe, run the pack installer. ONE command.
param([string]$Tag = 'vi_real')
$lock = 'E:\002.Github\043.ReverseEngine\artifacts\spelunky\live.lock'
$G = 'E:\GOGGalaxy\Spelunky'
if (Test-Path -LiteralPath $lock) { Write-Output ('REFUSED: lock held: ' + ((Get-Content -LiteralPath $lock) -join ' | ')); exit 3 }
if (Get-Process -Name Spelunky -ErrorAction SilentlyContinue) { Write-Output 'REFUSED: Spelunky running'; exit 4 }
Set-Content -LiteralPath $lock -Encoding ASCII -Value @('owner: VI chat (chat-142)', ('started: ' + (Get-Date -Format 's')), 'planned_minutes: 30', ('folder: ' + $G), ('note: ' + $Tag), 'pid: none yet')
$bk = 'E:\002.Github\043.ReverseEngine\game-backup\spelunky\' + $Tag
New-Item -ItemType Directory -Force $bk | Out-Null
Copy-Item -LiteralPath ($G + '\Data') -Destination ($bk + '\Data') -Recurse -Force
Copy-Item -LiteralPath ($G + '\Spelunky.exe') -Destination ($bk + '\Spelunky.exe') -Force
$a = (Get-ChildItem -LiteralPath ($G + '\Data') -Recurse -File | Measure-Object Length -Sum).Sum
$b = (Get-ChildItem -LiteralPath ($bk + '\Data') -Recurse -File | Measure-Object Length -Sum).Sum
Write-Output ('backup Data bytes: ' + $a + ' vs ' + $b)
if ($a -ne $b) { Write-Output 'BACKUP MISMATCH, not installing'; exit 5 }
& 'E:\002.Github\043.ReverseEngine\portable-patch\Spelunky-Vietnamese-v1\install.ps1' -GameDir $G
Write-Output ('install exit ' + $LASTEXITCODE)
