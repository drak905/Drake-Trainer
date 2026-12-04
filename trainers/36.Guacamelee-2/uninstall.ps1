# Removes the Guacamelee! 2 trainer (dinput8.dll + settings + log). Safe to re-run.
# Only the trainer's own files are removed; the Vietnamese pack (misc.dat, Game64.exe) and saves are never touched.
# Usage: uninstall.ps1 [-GameDir "D:\Games\Guacamelee2"]
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
function Test-GameDir([string]$p) { return ($p -and (Test-Path (Join-Path $p "Game64.exe")) -and (Test-Path (Join-Path $p "fmodstudio64.dll"))) }
if (-not $GameDir) {
  $mdir = "$env:ProgramData\Epic\EpicGamesLauncher\Data\Manifests"
  if (Test-Path $mdir) {
    foreach ($f in Get-ChildItem $mdir -Filter *.item -ErrorAction SilentlyContinue) {
      try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json } catch { continue }
      if ($j.DisplayName -match 'Guacamelee' -and (Test-GameDir $j.InstallLocation)) { $GameDir = $j.InstallLocation; break }
    }
  }
}
if (-not $GameDir) {
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($base in @("EpicGames","Epic Games","Program Files\Epic Games","Games")) {
      foreach ($n in @("Guacamelee2","Guacamelee! 2","Guacamelee 2")) {
        $p = Join-Path $d.Root "$base\$n"; if (-not $GameDir -and (Test-GameDir $p)) { $GameDir = $p }
      }
    }
  }
}
if (-not $GameDir) { $GameDir = Read-Host "Paste the game folder (contains Game64.exe)" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "Game64.exe not found in '$GameDir'." }
if (Get-Process -Name "Game64" -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$GameDir*" }) { throw "Close the game first." }
$m = Join-Path $GameDir "GuacTrainer_install_manifest.txt"
if (-not (Test-Path $m)) { Write-Host "No trainer install manifest in '$GameDir' - nothing to remove."; exit 0 }
$dll = Join-Path $GameDir "dinput8.dll"
if (Test-Path "$dll.orig") { Move-Item "$dll.orig" $dll -Force; Write-Host "Restored your previous dinput8.dll" } else { Remove-Item $dll -Force -ErrorAction SilentlyContinue }
foreach ($n in @("GuacTrainer.ini","GuacTrainer.log","trainer_selftest_report.json","trainer_selftest.flag","trainer_cmd.txt","trainer_peek.txt","trainer_player.bin","trainer_menu_open.flag")) { Remove-Item (Join-Path $GameDir $n) -Force -ErrorAction SilentlyContinue }
Remove-Item $m -Force
Write-Host "Trainer removed from $GameDir (game files, the Vietnamese pack and saves were never touched)."
