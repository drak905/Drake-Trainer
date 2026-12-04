# Removes the Next Up Hero Vietnamese plugin and sets a saved Vietnamese language back to English.
# The shared BepInEx core is removed only when no other plugin dll is left.
# Usage: uninstall.ps1 [-GameDir "E:\EpicGames\NextUpHero"] [-SaveDir "<folder with HeroUpSave.gs>"]
param([string]$GameDir = "", [string]$SaveDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "NextUpHero.exe"
$OwnManifestName  = "NuhVietnamese_install_manifest.txt"
$CoreManifestName = "NUH_core_manifest.txt"
$PluginDll = "BepInEx\plugins\NuhVietnamese.dll"
$PluginDir = "BepInEx\plugins\NuhVietnamese"

function Resolve-Installed([string]$p) {
  if (-not $p) { return "" }
  foreach ($c in @($p, (Join-Path $p "Game"))) { if (Test-Path (Join-Path $c $OwnManifestName)) { return $c } }
  return ""
}
function Find-Installed {
  $mdir = Join-Path $env:ProgramData "Epic\EpicGamesLauncher\Data\Manifests"
  if (Test-Path $mdir) {
    foreach ($f in Get-ChildItem $mdir -Filter *.item -ErrorAction SilentlyContinue) {
      try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json; $r = Resolve-Installed $j.InstallLocation; if ($r) { return $r } } catch {}
    }
  }
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("EpicGames","Epic Games","Program Files\Epic Games","Program Files (x86)\Epic Games","Games","Games\Epic Games")) {
      $base = Join-Path $d.Root $rel
      if (-not (Test-Path $base)) { continue }
      foreach ($c in @($base) + @(Get-ChildItem $base -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })) {
        $r = Resolve-Installed $c; if ($r) { return $r }
        foreach ($leaf in @("NextUpHero","Next Up Hero")) { $r = Resolve-Installed (Join-Path $c $leaf); if ($r) { return $r } }
      }
    }
  }
  return ""
}
$GameDir = if ($GameDir) { Resolve-Installed ($GameDir.Trim().Trim('"').TrimEnd('\')) } else { Find-Installed }
if (-not $GameDir) {
  $in = Read-Host "Drag the game folder (the one with '$ExeName', or its parent) into this window and press Enter"
  $GameDir = Resolve-Installed ($in.Trim().Trim('"').TrimEnd('\'))
}
if (-not $GameDir) { throw "No Vietnamese install manifest found - nothing to remove." }
if (Get-Process -Name "NextUpHero" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) { throw "Close the game first." }
$ownManifest  = Join-Path $GameDir $OwnManifestName
$coreManifest = Join-Path $GameDir $CoreManifestName

# ---- 1) saved language back to English (backup first, hash-checked) ----
if (-not $SaveDir) { $SaveDir = Join-Path $env:USERPROFILE "AppData\LocalLow\DigitalContinue\NextUpHero" }
$bk = Join-Path $GameDir ("NuhVietnamese_backup\" + (Get-Date -Format "yyyyMMdd-HHmmss"))
$save = Join-Path $SaveDir "HeroUpSave.gs"
if (Test-Path $save) {
  # HeroUpSave.gs is a .NET BinaryFormatter file. The language is a string record: 0x06, 4-byte object id, 1-byte length, UTF-8 text.
  $bytes = [IO.File]::ReadAllBytes($save)
  $pat = [Text.Encoding]::ASCII.GetBytes("Vietnamese")
  $hits = @()
  for ($i = 6; $i -le $bytes.Length - $pat.Length; $i++) {
    if ($bytes[$i - 1] -ne 10 -or $bytes[$i - 6] -ne 6) { continue }
    $ok = $true
    for ($k = 0; $k -lt $pat.Length; $k++) { if ($bytes[$i + $k] -ne $pat[$k]) { $ok = $false; break } }
    if ($ok) { $hits += $i }
  }
  if ($hits.Count -gt 0) {
    New-Item -ItemType Directory -Force $bk | Out-Null
    Copy-Item $save (Join-Path $bk "HeroUpSave.gs") -Force
    if ((Get-FileHash $save -Algorithm SHA256).Hash -ne (Get-FileHash (Join-Path $bk "HeroUpSave.gs") -Algorithm SHA256).Hash) { throw "Backup of HeroUpSave.gs does not match the original - nothing was changed." }
    $eng = [Text.Encoding]::ASCII.GetBytes("English")
    $ms = New-Object IO.MemoryStream
    $pos = 0
    foreach ($h in $hits) {
      $ms.Write($bytes, $pos, $h - 1 - $pos)                 # everything before the length byte
      $ms.WriteByte(7); $ms.Write($eng, 0, $eng.Length)       # length 7 + "English"
      $pos = $h + $pat.Length
    }
    $ms.Write($bytes, $pos, $bytes.Length - $pos)
    [IO.File]::WriteAllBytes($save, $ms.ToArray())
    Write-Host "Saved language set back to English in HeroUpSave.gs. Backup: $bk"
  } else { Write-Host "Saved language is not Vietnamese - save file untouched." }
} else { Write-Host "No save file found ($save) - nothing to reset." }
# the game also remembers the language in PlayerPrefs (registry); remove that entry only when it says Vietnamese
$rk = "HKCU:\Software\DigitalContinue\NextUpHero"
if (Test-Path $rk) {
  $key = Get-Item $rk
  foreach ($n in $key.GetValueNames()) {
    if ($n -notlike "I2 Language_h*") { continue }
    $v = $key.GetValue($n)
    $txt = if ($v -is [byte[]]) { [Text.Encoding]::UTF8.GetString($v).TrimEnd([char]0) } else { [string]$v }
    if ($txt -eq "Vietnamese") {
      New-Item -ItemType Directory -Force $bk | Out-Null
      & reg.exe export "HKCU\Software\DigitalContinue\NextUpHero" (Join-Path $bk "NextUpHero_prefs.reg") /y | Out-Null
      Remove-ItemProperty -Path $rk -Name $n
      Write-Host "Removed the remembered Vietnamese language from the game's registry settings. Backup: $bk"
    }
  }
}

# ---- 2) remove the plugin ----
Remove-Item (Join-Path $GameDir $PluginDir) -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item (Join-Path $GameDir $PluginDll) -Force -ErrorAction SilentlyContinue
Remove-Item $ownManifest -Force

# ---- 3) shared core only when no other plugin dll is left ----
$others = @()
foreach ($d in @("BepInEx\plugins","BepInEx\patchers")) {
  $p = Join-Path $GameDir $d
  if (Test-Path $p) { $others += @(Get-ChildItem $p -Recurse -File -Filter *.dll -Force -ErrorAction SilentlyContinue) }
}
if ($others.Count -gt 0) {
  Write-Host "Other BepInEx plugins found ($(($others | ForEach-Object { $_.Name }) -join ', ')) - the shared BepInEx core is kept so they keep working."
} elseif (-not (Test-Path $coreManifest)) {
  Write-Host "The BepInEx core was not installed by this pack - left as it is."
} else {
  $files = @(Get-Content $coreManifest)
  foreach ($r in $files) { $p = Join-Path $GameDir $r; if (Test-Path $p) { Remove-Item $p -Force } }
  if ($files -contains "BepInEx\core\BepInEx.dll") { Remove-Item (Join-Path $GameDir "BepInEx") -Recurse -Force -ErrorAction SilentlyContinue }
  Remove-Item $coreManifest -Force
  Write-Host "BepInEx core removed (no other plugin was installed)."
}
Write-Host "Vietnamese plugin removed from $GameDir"
