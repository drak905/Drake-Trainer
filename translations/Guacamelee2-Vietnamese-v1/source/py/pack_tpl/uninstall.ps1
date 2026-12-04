# Removes the Guacamelee! 2 Vietnamese patch (restores the original Game64.exe and misc.dat byte for byte). Safe to re-run.
# Only the two patched files and the VietnamesePatch_backup folder are touched; trainer files and saves are never touched.
# Usage: uninstall.ps1 [-GameDir "D:\Games\Guacamelee2"]
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeVanilla  = "@@EXE_VANILLA@@"
$ExePatched  = "@@EXE_PATCHED@@"
$MiscVanilla = "@@MISC_VANILLA@@"
$MiscPatched = "@@MISC_PATCHED@@"
function Test-GameDir([string]$p) { return ($p -and (Test-Path (Join-Path $p "Game64.exe")) -and (Test-Path (Join-Path $p "fmodstudio64.dll"))) }
function Sha([string]$f) { return (Get-FileHash -Algorithm SHA256 -LiteralPath $f).Hash.ToUpper() }
if (-not $GameDir) {
  $mdir = "$env:ProgramData\Epic\EpicGamesLauncher\Data\Manifests"
  if (Test-Path $mdir) {
    foreach ($f in Get-ChildItem $mdir -Filter *.item -ErrorAction SilentlyContinue) {
      try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json } catch { continue }
      if ($j.DisplayName -match 'Guacamelee.*2' -and (Test-GameDir $j.InstallLocation)) { $GameDir = $j.InstallLocation; break }
    }
  }
}
if (-not $GameDir) {   # no Epic manifest: look in common folders on every fixed drive
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($base in @("EpicGames","Epic Games","Program Files\Epic Games","Games","SteamLibrary\steamapps\common","Program Files (x86)\Steam\steamapps\common")) {
      foreach ($n in @("Guacamelee2","Guacamelee 2","Guacamelee! 2")) {
        $p = Join-Path $d.Root "$base\$n"; if (-not $GameDir -and (Test-GameDir $p)) { $GameDir = $p }
      }
    }
  }
}
if (-not $GameDir) { $GameDir = Read-Host "Paste the game folder (contains Game64.exe)" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (-not (Test-GameDir $GameDir)) { throw "Game64.exe not found in '$GameDir'." }
if (Get-Process -Name "Game64" -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "$GameDir*" }) { throw "Close the game first." }

$xd      = Join-Path $PSScriptRoot "tools\xdelta3.exe"
$payload = Join-Path $PSScriptRoot "payload"
$backup  = Join-Path $GameDir "VietnamesePatch_backup"
$manifest = Join-Path $GameDir "VietnamesePatch_install_manifest.txt"
$files = @(
  @{ Name = "Game64.exe"; Vanilla = $ExeVanilla;  Patched = $ExePatched;  Delta = "Game64.exe.revert.xdelta" },
  @{ Name = "misc.dat";   Vanilla = $MiscVanilla; Patched = $MiscPatched; Delta = "misc.dat.revert.xdelta" }
)
$ok = $true
foreach ($f in $files) {
  $path = Join-Path $GameDir $f.Name
  $h = Sha $path
  if ($h -eq $f.Vanilla) { Write-Host "$($f.Name): already original"; continue }
  $bak = Join-Path $backup $f.Name
  if ((Test-Path $bak) -and ((Sha $bak) -eq $f.Vanilla)) {
    Copy-Item $bak $path -Force
    Write-Host "Restored $($f.Name) from backup"
  } elseif ($h -eq $f.Patched) {
    $tmp = "$path.vi_tmp"
    & $xd -d -f -s $path (Join-Path $payload $f.Delta) $tmp
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $tmp) -or (Sha $tmp) -ne $f.Vanilla) { Remove-Item $tmp -Force -ErrorAction SilentlyContinue; throw "Could not rebuild the original $($f.Name)." }
    Move-Item $tmp $path -Force
    Write-Host "Restored $($f.Name) (rebuilt from the patched file)"
  } else {
    $ok = $false
    Write-Warning "$($f.Name) is neither the original nor the patched file - left untouched (use Epic 'Verify' to restore it)."
  }
}
if ($ok) {
  Remove-Item $backup -Recurse -Force -ErrorAction SilentlyContinue
  Remove-Item $manifest -Force -ErrorAction SilentlyContinue
  Write-Host "Vietnamese patch removed from $GameDir (saves and trainer files were never touched)."
} else {
  Write-Host "Backup folder kept because a file could not be restored."
}
Write-Host "Note: if the game language was left on Tieng Viet, choose another language in Options > Language."
