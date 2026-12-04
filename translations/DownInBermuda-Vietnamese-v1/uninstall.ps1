# Removes everything install.ps1 added to Down in Bermuda (and restores a previously existing winmm.dll).
# Does not touch version.dll or any trainer file. Canadian French is available again in the language list.
param([string]$GameDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "DowninBermuda.exe"
$ManifestName = "DownInBermuda_Vietnamese_install_manifest.txt"
if (-not $GameDir) {
  if (-not $GameDir) {
    $man = Join-Path $env:ProgramData "Epic\EpicGamesLauncher\Data\Manifests"
    if (Test-Path $man) { foreach ($f in (Get-ChildItem $man -Filter *.item -ErrorAction SilentlyContinue)) { try { $j = Get-Content -Raw $f.FullName | ConvertFrom-Json; if ($j.InstallLocation -and (Test-Path -LiteralPath (Join-Path $j.InstallLocation $ManifestName))) { $GameDir = $j.InstallLocation; break } } catch {} } }
  }
  if (-not $GameDir) {
    foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
      foreach ($rel in @("EpicGames","Epic Games","Program Files\Epic Games","Games")) {
        $root = Join-Path $d.Root $rel
        if (Test-Path -LiteralPath $root) { foreach ($c in (Get-ChildItem -LiteralPath $root -Directory -ErrorAction SilentlyContinue)) { if (Test-Path -LiteralPath (Join-Path $c.FullName $ManifestName)) { $GameDir = $c.FullName; break } } }
        if ($GameDir) { break }
      }
      if ($GameDir) { break }
    }
  }
}
if (-not $GameDir) { $GameDir = Read-Host "Paste the folder that contains '$ExeName'" }
$GameDir = $GameDir.Trim('"').TrimEnd('\')
if (Get-Process -Name "DowninBermuda" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path.StartsWith($GameDir, [StringComparison]::OrdinalIgnoreCase) }) { throw "Close the game first." }
$manifest = Join-Path $GameDir $ManifestName
if (-not (Test-Path -LiteralPath $manifest)) { throw "No install manifest in '$GameDir' - nothing to remove." }

foreach ($r in (Get-Content -LiteralPath $manifest | Where-Object { $_ })) {
  $p = Join-Path $GameDir $r
  if (Test-Path -LiteralPath $p) { Remove-Item -LiteralPath $p -Force }
}
$bak = Join-Path $GameDir "winmm.dll.pre-vi"
if (Test-Path -LiteralPath $bak) { Move-Item -LiteralPath $bak (Join-Path $GameDir "winmm.dll") -Force; Write-Host "Restored your previous winmm.dll" }
Remove-Item -LiteralPath (Join-Path $GameDir "bermuda_vi.log") -Force -ErrorAction SilentlyContinue
$d = Join-Path $GameDir "BermudaVietnamese"
if ((Test-Path -LiteralPath $d) -and -not (Get-ChildItem -LiteralPath $d -Force)) { Remove-Item -LiteralPath $d -Force }
Remove-Item -LiteralPath $manifest -Force
Write-Host "Vietnamese pack removed from $GameDir. If the game was set to Vietnamese, the same slot now shows Canadian French again (Options > Language) - choose another language if you like."
