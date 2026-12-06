# Put the VI scratch copy back to vanilla files (keeps its Data\config.txt), then run the pack's real install.ps1 on it.
# Refuses while any Spelunky process runs.
param([string]$Dir = 'E:\scratch\spelunky-vi', [string]$Pack = 'E:\002.Github\043.ReverseEngine\portable-patch\Spelunky-Vietnamese-v1')
if (Get-Process -Name Spelunky -ErrorAction SilentlyContinue) { Write-Output 'REFUSED: a Spelunky process is running'; exit 3 }
$G = 'E:\GOGGalaxy\Spelunky'
Get-ChildItem $Dir -Recurse -Filter *.VANILLA | Remove-Item -Force
Copy-Item "$G\Spelunky.exe" $Dir -Force
Copy-Item "$G\Data\Textures\*" "$Dir\Data\Textures" -Force
Copy-Item "$G\Data\Localization\*" "$Dir\Data\Localization" -Force
& powershell -NoProfile -ExecutionPolicy Bypass -File "$Pack\install.ps1" -GameDir $Dir
