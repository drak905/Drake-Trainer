# Start the REAL game folder while this chat already holds live.lock (taken by real_install.ps1). Records pid in the lock.
$lock = 'E:\002.Github\043.ReverseEngine\artifacts\spelunky\live.lock'
$G = 'E:\GOGGalaxy\Spelunky'
$t = Get-Content -LiteralPath $lock -ErrorAction Stop
if (-not ($t -match 'owner: VI chat')) { Write-Output 'REFUSED: lock is not mine'; exit 3 }
if (Get-Process -Name Spelunky -ErrorAction SilentlyContinue) { Write-Output 'REFUSED: a Spelunky process is running'; exit 4 }
Copy-Item -LiteralPath 'E:\scratch\spelunky-vi\Data\config.txt' -Destination ($G + '\Data\config.txt') -Force
$proc = Start-Process -FilePath ($G + '\Spelunky.exe') -WorkingDirectory $G -PassThru
($t -replace 'pid: .*', ('pid: ' + $proc.Id)) | Set-Content -LiteralPath $lock -Encoding ASCII
Write-Output ('STARTED pid ' + $proc.Id)
