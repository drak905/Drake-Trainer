# Guacamelee! 2 - Vietnamese language patch installer. Safe to re-run.
# Adds "Tieng Viet" as the 10th entry of Options > Language.  Patches two game files:
#   Game64.exe (adds the 10th language entry, Vietnamese uses the Latin font set)
#   misc.dat   (Vietnamese text + fonts with Vietnamese letters; it fills the unused ChineseTraditional slot,
#               so no shipped language is lost)
# The originals are kept in <game folder>\VietnamesePatch_backup so Uninstall.bat can restore them byte for byte.
# Nothing else is touched (saves, trainer files such as dinput8.dll / GuacTrainer.ini stay as they are).
# Usage: install.ps1 [-GameDir "D:\Games\Guacamelee2"]
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"

$ExeVanilla  = "06E0E9646B3B5F67A855EFBAE9CD1A6DA708176E4FD5EF634E7AB711258B1976"
$ExePatched  = "96BC0E618D80342DE1B84C17D01B52DAA26594DC6359869B21B45EB5224174A3"
$MiscVanilla = "A965DEC57631CA1209874273B802ADB3F7C11E00177A2024E8751808C22D0C64"
$MiscPatched = "E7A1E8079407EFF32565CE2E4933595006FBAFA8BCF330A2129CA43ADCCF7659"

function Test-GameDir([string]$p) {
  return ($p -and (Test-Path (Join-Path $p "Game64.exe")) -and (Test-Path (Join-Path $p "fmodstudio64.dll")) -and (Test-Path (Join-Path $p "misc.dat")))
}
function Find-Game {
  $mdir = "$env:ProgramData\Epic\EpicGamesLauncher\Data\Manifests"
  if (Test-Path $mdir) {
    foreach ($f in Get-ChildItem $mdir -Filter *.item -ErrorAction SilentlyContinue) {
      try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json } catch { continue }
      if ($j.DisplayName -match 'Guacamelee.*2' -and (Test-GameDir $j.InstallLocation)) { return $j.InstallLocation }
    }
  }
  $names = @("Guacamelee2","Guacamelee 2","Guacamelee! 2")
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($base in @("EpicGames","Epic Games","Program Files\Epic Games","Games","SteamLibrary\steamapps\common","Program Files (x86)\Steam\steamapps\common")) {
      foreach ($n in $names) { $p = Join-Path $d.Root "$base\$n"; if (Test-GameDir $p) { return $p } }
    }
  }
  return ""
}
function Sha([string]$f) { return (Get-FileHash -Algorithm SHA256 -LiteralPath $f).Hash.ToUpper() }

if (-not $GameDir) { $GameDir = Find-Game }
if (-not $GameDir) { $GameDir = Read-Host "Game folder not found automatically. Paste the folder that contains Game64.exe" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "Game64.exe / misc.dat not found in '$GameDir'." }
if (Get-Process -Name "Game64" -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$GameDir*" }) { throw "Close the game first, then run the installer again." }

$xd      = Join-Path $PSScriptRoot "tools\xdelta3.exe"
$payload = Join-Path $PSScriptRoot "payload"
$backup  = Join-Path $GameDir "VietnamesePatch_backup"
$manifest = Join-Path $GameDir "VietnamesePatch_install_manifest.txt"
if (-not (Test-Path $xd)) { throw "tools\xdelta3.exe is missing - extract the whole zip, not only some files." }

$files = @(
  @{ Name = "Game64.exe"; Vanilla = $ExeVanilla;  Patched = $ExePatched;  Delta = "Game64.exe.xdelta" },
  @{ Name = "misc.dat";   Vanilla = $MiscVanilla; Patched = $MiscPatched; Delta = "misc.dat.xdelta" }
)

# 1) check what we have
$todo = @()
foreach ($f in $files) {
  $path = Join-Path $GameDir $f.Name
  $h = Sha $path
  if ($h -eq $f.Patched) { Write-Host "$($f.Name): already patched"; continue }
  if ($h -ne $f.Vanilla) {
    throw ("$($f.Name) is not the build this patch was made for (SHA-256 $h).`n" +
           "Expected the Epic build of 2023-07-07 (Game64.exe 7,563,776 bytes).`n" +
           "If the game was updated or modified, restore the original files (Epic: Verify) and try again.")
  }
  $todo += $f
}
if ($todo.Count -eq 0) { Write-Host "Nothing to do - the Vietnamese patch is already installed in $GameDir"; exit 0 }

# 2) back up the originals once, then patch through temp files (a game file is replaced only after the result is verified)
New-Item -ItemType Directory -Force $backup | Out-Null
foreach ($f in $todo) {
  $path = Join-Path $GameDir $f.Name
  $bak  = Join-Path $backup $f.Name
  if (-not (Test-Path $bak)) { Copy-Item $path $bak -Force }
  $tmp = Join-Path $GameDir ($f.Name + ".vi_tmp")
  Remove-Item $tmp -Force -ErrorAction SilentlyContinue
  & $xd -d -f -s $bak (Join-Path $payload $f.Delta) $tmp
  if ($LASTEXITCODE -ne 0 -or -not (Test-Path $tmp)) { Remove-Item $tmp -Force -ErrorAction SilentlyContinue; throw "xdelta failed for $($f.Name)." }
  if ((Sha $tmp) -ne $f.Patched) { Remove-Item $tmp -Force; throw "Patched $($f.Name) failed verification - nothing was changed." }
  Move-Item $tmp $path -Force
  Write-Host "Patched $($f.Name)"
}
@("Game64.exe","misc.dat","VietnamesePatch_backup") | Set-Content $manifest
Write-Host ""
Write-Host "Done.  Start the game, then choose:  Options > Language > Tieng Viet  (the 10th entry)."
Write-Host "To undo: run Uninstall.bat.  (Epic's 'Verify' also restores the original files.)"
