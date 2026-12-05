# Removes the Moonlighter Vietnamese plugin and sets a saved Vietnamese language back to English.
# The shared BepInEx core is removed only when no other plugin is left AND Moonlighter_core_manifest.txt shows a pack of ours added it.
# Usage: uninstall.ps1 [-GameDir "D:\GOG Games\Moonlighter"] [-SaveDir "<folder with options.ini>"]
param([string]$GameDir = "", [string]$SaveDir = "")
$ErrorActionPreference = "Stop"
$ExeName = "Moonlighter.exe"
$GogId   = "2147483047"
$OwnManifestName  = "MoonlighterVietnamese_install_manifest.txt"
$CoreManifestName = "Moonlighter_core_manifest.txt"
$PluginRel = "BepInEx\plugins\MoonlighterVietnamese.dll"
$DataRel   = "BepInEx\plugins\MoonlighterVietnamese"
$EnglishName = "English (United States)"      # the name the game itself saves for English

function Find-Installed {
  foreach ($k in @("HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\$GogId", "HKLM:\SOFTWARE\GOG.com\Games\$GogId", "HKCU:\SOFTWARE\GOG.com\Games\$GogId")) {
    try { $p = (Get-ItemProperty $k -ErrorAction Stop).path; if ($p -and (Test-Path (Join-Path $p $OwnManifestName))) { return $p } } catch {}
  }
  foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
    foreach ($rel in @("GOGGalaxy","GOG Galaxy\Games","GOG Games","GOG","Program Files (x86)\GOG Galaxy\Games","Program Files\GOG Galaxy\Games","Games","Games\GOG Galaxy","Games\GOG Games")) {
      $base = Join-Path $d.Root $rel
      if (-not (Test-Path $base)) { continue }
      foreach ($c in @($base) + @(Get-ChildItem $base -Directory -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName })) {
        if (Test-Path (Join-Path $c $OwnManifestName)) { return $c }
        $p = Join-Path $c "Moonlighter"; if (Test-Path (Join-Path $p $OwnManifestName)) { return $p }
      }
    }
  }
  return ""
}
if (-not $GameDir) { $GameDir = Find-Installed }
if (-not $GameDir) { $GameDir = Read-Host "Drag the folder that contains '$ExeName' into this window and press Enter" }
$GameDir = $GameDir.Trim().Trim('"').TrimEnd('\')
if (Get-Process -Name "Moonlighter" -ErrorAction SilentlyContinue | Where-Object { $_.Path -and $_.Path -like "$GameDir*" }) { throw "Close the game first." }
$ownManifest  = Join-Path $GameDir $OwnManifestName
$coreManifest = Join-Path $GameDir $CoreManifestName
if (-not (Test-Path $ownManifest)) { throw "No Vietnamese install manifest in '$GameDir' - nothing to remove." }

# ---- 1) saved language back to English (backup first, hash-checked) ----
if (-not $SaveDir) { $SaveDir = Join-Path $env:USERPROFILE "AppData\LocalLow\11BitStudios\Moonlighter" }
$opt = Join-Path $SaveDir "options.ini"
if (Test-Path $opt) {
  $enc = [Text.Encoding]::GetEncoding(28591)            # Latin-1: bytes pass through unchanged, only ASCII text is touched
  $bytes = [IO.File]::ReadAllBytes($opt)
  $txt = $enc.GetString($bytes)
  if ($txt -match '(?im)^\s*Language\s*=\s*Vietnamese\s*\r?$') {
    $bk = Join-Path $SaveDir ("MoonlighterVietnamese_options_backup\" + (Get-Date -Format "yyyyMMdd-HHmmss"))   # next to options.ini, so the game folder stays clean
    New-Item -ItemType Directory -Force $bk | Out-Null
    $bkf = Join-Path $bk "options.ini"
    Copy-Item $opt $bkf -Force
    if ((Get-FileHash $opt -Algorithm SHA256).Hash -ne (Get-FileHash $bkf -Algorithm SHA256).Hash) { throw "Backup of options.ini does not match the original - nothing was changed." }
    $new = [regex]::Replace($txt, '(?im)^(\s*Language\s*=\s*)Vietnamese(\s*\r?)$', ('${1}' + $EnglishName + '${2}'))
    [IO.File]::WriteAllBytes($opt, $enc.GetBytes($new))
    Write-Host "Saved language set back to $EnglishName in options.ini. Backup: $bk"
  } else { Write-Host "No saved Vietnamese language found - options.ini untouched." }
} else { Write-Host "No options.ini found ($opt) - nothing to reset." }

# ---- 2) remove the plugin ----
Remove-Item (Join-Path $GameDir $PluginRel) -Force -ErrorAction SilentlyContinue
Remove-Item (Join-Path $GameDir $DataRel) -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item (Join-Path $GameDir "BepInEx\config\com.drake.moonlighter.vietnamese.cfg") -Force -ErrorAction SilentlyContinue
Remove-Item $ownManifest -Force

# ---- 3) shared core only when nothing else is left ----
$others = @()
foreach ($d in @("BepInEx\plugins","BepInEx\patchers")) {
  $p = Join-Path $GameDir $d
  if (Test-Path $p) { $others += @(Get-ChildItem $p -Force -ErrorAction SilentlyContinue) }
}
if ($others.Count -gt 0) {
  Write-Host "Other BepInEx plugins found ($($others.Name -join ', ')) - the shared BepInEx core is kept so they keep working."
} elseif (-not (Test-Path $coreManifest)) {
  Write-Host "The BepInEx core was not installed by this pack - left as it is."
} else {
  $files = @(Get-Content $coreManifest)
  foreach ($r in $files) { $p = Join-Path $GameDir $r; if (Test-Path $p -PathType Leaf) { Remove-Item $p -Force } }
  if ($files -contains "BepInEx\core\BepInEx.dll") { Remove-Item (Join-Path $GameDir "BepInEx") -Recurse -Force -ErrorAction SilentlyContinue }
  Remove-Item $coreManifest -Force
  Write-Host "BepInEx core removed (no other plugin was installed)."
}
Write-Host "Vietnamese plugin removed from $GameDir"
