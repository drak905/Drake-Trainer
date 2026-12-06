# plugins-merge.ps1 - shared by the Treasure of Nadia Trainer pack and the Treasure of Nadia Vietnamese pack.
# Dot-source it:  . .\plugins-merge.ps1
# The two packs edit ONE game file, <game>\www\js\plugins.js (RPG Maker MV plugin list). Rules:
#   Entry order is always: ...game entries..., DrakeVI, DrakeTrainer   (whichever pack is installed first).
#   Only the lines named DrakeVI and DrakeTrainer are added or removed. Every other line is kept as it is.
#   The file is handled line by line (no JSON re-write): UTF-8 without BOM, same line ending as the original (LF in the shipped game).
#   plugins.js.orig is a byte copy made once by whichever pack installs first. When the last pack goes and the
#   file is byte-identical to plugins.js.orig (SHA-256), the .orig is deleted.
#   Refused (nothing written): a file that is not the RPG Maker layout, a changed file that has no .orig,
#   Game.exe running from this folder.
$ErrorActionPreference = 'Stop'

$script:PlFile    = 'www\js\plugins.js'
$script:PlLines   = [ordered]@{
    vi      = '{"name":"DrakeVI","status":true,"description":"Drake Vietnamese pack","parameters":{}}'
    trainer = '{"name":"DrakeTrainer","status":true,"description":"Drake Trainer","parameters":{}}'
}
$script:PlNames   = @{ vi = 'DrakeVI'; trainer = 'DrakeTrainer' }

function Pl-Path([string]$Dir) { Join-Path $Dir $script:PlFile }

function Pl-AssertGameNotRunning([string]$Dir) {
    $exe = (Join-Path $Dir 'Game.exe').ToLowerInvariant()
    $run = Get-Process -ErrorAction SilentlyContinue | Where-Object { try { $_.Path -and $_.Path.ToLowerInvariant() -eq $exe } catch { $false } }
    if ($run) { throw "Game.exe is running from this folder (PID $($run[0].Id)). Close the game and run this again." }
}

# Reads plugins.js and splits it: header lines, entry lines (without trailing comma), footer. Throws on an unknown layout.
function Pl-Read([string]$Dir) {
    $f = Pl-Path $Dir
    if (-not (Test-Path -LiteralPath $f)) { throw "www\js\plugins.js is missing in '$Dir'." }
    $bytes = [IO.File]::ReadAllBytes($f)
    if ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF) { throw "plugins.js has a BOM. This pack does not know that layout. Nothing was changed." }
    $text = (New-Object Text.UTF8Encoding($false, $true)).GetString($bytes)
    $eol = if ($text.Contains("`r`n")) { "`r`n" } else { "`n" }
    if ($eol -eq "`n" -and $text.Contains("`r")) { throw "plugins.js has mixed line endings. Nothing was changed." }
    $lines = [System.Collections.Generic.List[string]]($text -split [regex]::Escape($eol))
    # shipped layout ends with the footer line then an empty string after the last EOL
    if ($lines.Count -lt 6 -or $lines[$lines.Count - 1] -ne '' -or $lines[$lines.Count - 2] -ne '];') { throw "plugins.js does not end with '];' and a line break. Nothing was changed." }
    $open = -1
    for ($i = 0; $i -lt $lines.Count; $i++) { if ($lines[$i] -eq '[') { $open = $i; break } }
    if ($open -lt 1 -or $lines[$open - 1] -ne 'var $plugins =') { throw "plugins.js does not have the 'var `$plugins =' / '[' header. Nothing was changed." }
    $head = @($lines[0..$open])
    $entries = New-Object System.Collections.Generic.List[string]
    for ($i = $open + 1; $i -lt $lines.Count - 2; $i++) {
        $l = $lines[$i]
        if ($l -eq '') { throw "plugins.js has an empty line inside the plugin list. Nothing was changed." }
        $core = if ($i -lt $lines.Count - 3) {
            if (-not $l.EndsWith(',')) { throw "plugins.js entry on line $($i+1) has no trailing comma. Nothing was changed." }
            $l.Substring(0, $l.Length - 1)
        } else {
            if ($l.EndsWith(',')) { throw "plugins.js last entry has a trailing comma. Nothing was changed." }
            $l
        }
        if (-not ($core.StartsWith('{"name":"') -and $core.EndsWith('}'))) { throw "plugins.js line $($i+1) is not a plugin entry. Nothing was changed." }
        $entries.Add($core)
    }
    if ($entries.Count -eq 0) { throw "plugins.js has no plugin entries. Nothing was changed." }
    [pscustomobject]@{ Head = $head; Entries = $entries; Eol = $eol; Path = $f }
}

function Pl-NameOf([string]$Entry) { if ($Entry -match '^\{"name":"([^"]*)"') { $Matches[1] } else { '' } }

function Pl-State([string]$Dir) {
    $r = Pl-Read $Dir
    $names = @($r.Entries | ForEach-Object { Pl-NameOf $_ })
    [pscustomobject]@{
        Vi      = ($names -contains $script:PlNames.vi)
        Trainer = ($names -contains $script:PlNames.trainer)
        Count   = $names.Count
        Order   = (($names | Where-Object { $_ -like 'Drake*' }) -join ',')
    }
}

function Pl-Sha([string]$p) { if (Test-Path -LiteralPath $p) { (Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash } else { '(absent)' } }

# Turn one pack on or off. Pack = 'vi' or 'trainer'. Idempotent. Returns the new state.
function Pl-SetPack([string]$Dir, [string]$Pack, [bool]$On) {
    if (@('vi', 'trainer') -notcontains $Pack) { throw "Pl-SetPack: unknown pack '$Pack'." }
    Pl-AssertGameNotRunning $Dir
    $r = Pl-Read $Dir                      # validates; throws before anything is written
    $f = $r.Path
    $orig = "$f.orig"
    $st = Pl-State $Dir
    if (-not (Test-Path -LiteralPath $orig)) {
        if ($st.Vi -or $st.Trainer) {
            throw "plugins.js already lists a Drake pack and there is no plugins.js.orig. Repair the game in GOG Galaxy (restores plugins.js) and run this again. Nothing was changed."
        }
        if ($On) { Copy-Item -LiteralPath $f -Destination $orig }
    }
    $vi = $st.Vi; $tr = $st.Trainer
    if ($Pack -eq 'vi') { $vi = $On } else { $tr = $On }
    $keep = @($r.Entries | Where-Object { @($script:PlNames.vi, $script:PlNames.trainer) -notcontains (Pl-NameOf $_) })
    $all = New-Object System.Collections.Generic.List[string]
    foreach ($e in $keep) { $all.Add($e) }
    if ($vi) { $all.Add($script:PlLines.vi) }
    if ($tr) { $all.Add($script:PlLines.trainer) }
    $out = New-Object System.Collections.Generic.List[string]
    foreach ($h in $r.Head) { $out.Add($h) }
    for ($i = 0; $i -lt $all.Count; $i++) { $out.Add($(if ($i -lt $all.Count - 1) { $all[$i] + ',' } else { $all[$i] })) }
    $out.Add('];')
    $text = ($out -join $r.Eol) + $r.Eol
    $tmp = "$f.drake.tmp"
    [IO.File]::WriteAllText($tmp, $text, (New-Object Text.UTF8Encoding($false)))
    # the new file must still be a valid plugin list before it replaces the old one
    $json = $text.Substring($text.IndexOf('[')); $json = $json.TrimEnd().TrimEnd(';')
    try { [void](ConvertFrom-Json -InputObject $json) } catch { Remove-Item -LiteralPath $tmp -Force; throw "The new plugins.js would not be valid. Nothing was changed." }
    Move-Item -LiteralPath $tmp -Destination $f -Force
    if (-not $vi -and -not $tr -and (Test-Path -LiteralPath $orig)) {
        if ((Pl-Sha $f) -eq (Pl-Sha $orig)) { Remove-Item -LiteralPath $orig -Force }
        else { Write-Warning "plugins.js differs from plugins.js.orig after the last pack was removed (the game or another tool changed it). plugins.js.orig was kept." }
    }
    Pl-State $Dir
}
