# config-merge.ps1 - shared by the Space Grunts 2 Trainer pack and the Space Grunts 2 Vietnamese pack.
# Dot-source it:  . .\config-merge.ps1
# The two packs edit ONE game file, <game>\config.json (packr launcher). Rules:
#   classPath order is always:  [SpaceGrunts2VI.jar]  spacegrunts2.dat  [SpaceGrunts2Trainer.jar]
#       (Vietnamese jar at the FRONT so its patched GUI class wins; trainer jar at the END)
#   mainClass is the game's own class, or drake.spacegrunts2.Boot while the trainer is installed.
#       Only the trainer pack changes it. The Vietnamese pack never touches mainClass.
#   Everything else in config.json (vmArgs, useZgcIfSupportedOs ...) is kept as it is.
#   The file is parsed and written back (no text replace), UTF-8 without BOM, LF, 2-space indent,
#   byte-identical to the original when no pack is installed.
#   config.json.orig is made once by whichever pack installs first, and is removed when
#   the last pack goes and config.json is back to the original bytes.
#   An unknown classPath entry or an unknown mainClass is refused (nothing is written).
$ErrorActionPreference = 'Stop'

$script:SgGameDat      = 'spacegrunts2.dat'
$script:SgViJar        = 'SpaceGrunts2VI.jar'
$script:SgTrainerJar   = 'SpaceGrunts2Trainer.jar'
$script:SgOriginalMain = 'com.orangepixel.spacegrunts2.desktop.Main'
$script:SgTrainerMain  = 'drake.spacegrunts2.Boot'

function Sg-JsonStr([string]$s) {
    $sb = New-Object Text.StringBuilder
    [void]$sb.Append('"')
    foreach ($ch in $s.ToCharArray()) {
        switch ($ch) {
            '"'  { [void]$sb.Append('\"') }
            '\'  { [void]$sb.Append('\\') }
            default {
                if ([int]$ch -lt 32) { [void]$sb.AppendFormat('\u{0:x4}', [int]$ch) } else { [void]$sb.Append($ch) }
            }
        }
    }
    [void]$sb.Append('"')
    $sb.ToString()
}

# Writes the launcher json in the layout the game ships with. Only strings, booleans, numbers and string arrays are allowed.
function Sg-ToJson($Obj) {
    $parts = @()
    foreach ($p in @($Obj.PSObject.Properties)) {
        $v = $p.Value
        $k = '  ' + (Sg-JsonStr $p.Name) + ': '
        if ($v -is [array]) {
            $items = @($v)
            if ($items.Count -eq 0) { $parts += ($k + '[]'); continue }
            foreach ($i in $items) { if ($i -isnot [string]) { throw "config.json has an array with a non-text item ('$($p.Name)'). Nothing was changed." } }
            $parts += ($k + "[`n" + ((@($items | ForEach-Object { '    ' + (Sg-JsonStr $_) })) -join ",`n") + "`n  ]")
        }
        elseif ($v -is [bool])   { $parts += ($k + $(if ($v) { 'true' } else { 'false' })) }
        elseif ($v -is [string]) { $parts += ($k + (Sg-JsonStr $v)) }
        elseif ($v -is [int] -or $v -is [long] -or $v -is [double]) { $parts += ($k + ([string]::Format([Globalization.CultureInfo]::InvariantCulture, '{0}', $v))) }
        else { throw "config.json has a value of an unexpected type ('$($p.Name)'). Nothing was changed." }
    }
    "{`n" + ($parts -join ",`n") + "`n}"
}

function Sg-ConfigPath([string]$Dir) { Join-Path $Dir 'config.json' }

function Sg-ReadConfig([string]$Dir) {
    $f = Sg-ConfigPath $Dir
    if (-not (Test-Path -LiteralPath $f)) { throw "config.json is missing in '$Dir'." }
    $o = [IO.File]::ReadAllText($f) | ConvertFrom-Json
    if ($null -eq $o.classPath -or $null -eq $o.mainClass -or $o.classPath -isnot [array]) {
        throw "config.json has an unexpected layout (no classPath array or mainClass). Nothing was changed."
    }
    foreach ($e in @($o.classPath)) {
        if (@($script:SgGameDat, $script:SgViJar, $script:SgTrainerJar) -notcontains $e) {
            throw "config.json classPath has an entry this pack does not know ('$e'). Another tool changed it. Nothing was changed."
        }
    }
    if (@($o.classPath) -notcontains $script:SgGameDat) { throw "config.json classPath does not list $($script:SgGameDat). Nothing was changed." }
    if (@($script:SgOriginalMain, $script:SgTrainerMain) -notcontains [string]$o.mainClass) {
        throw "config.json mainClass is '$($o.mainClass)'. Another tool changed it. Nothing was changed."
    }
    return $o
}

# State of the file: which packs are in it.
function Sg-ConfigState([string]$Dir) {
    $o = Sg-ReadConfig $Dir
    $cp = @($o.classPath)
    [pscustomobject]@{
        Vi        = ($cp -contains $script:SgViJar)
        Trainer   = ($cp -contains $script:SgTrainerJar)
        MainClass = [string]$o.mainClass
        ClassPath = ($cp -join ',')
    }
}

# Turn one pack on or off. Pack = 'vi' or 'trainer'. Returns the new state. Idempotent.
# Call it BEFORE writing anything else in the game folder fails, i.e. copy the jar first, then call this last.
function Sg-SetPack([string]$Dir, [string]$Pack, [bool]$On) {
    if (@('vi','trainer') -notcontains $Pack) { throw "Sg-SetPack: unknown pack '$Pack'." }
    $o = Sg-ReadConfig $Dir            # validates; throws before anything is written
    $f = Sg-ConfigPath $Dir
    $orig = "$f.orig"
    if (-not (Test-Path -LiteralPath $orig)) {
        $st0 = Sg-ConfigState $Dir
        if ($st0.Vi -or $st0.Trainer -or $st0.MainClass -ne $script:SgOriginalMain) {
            throw "config.json is already changed and there is no config.json.orig. Restore the original config.json (repair the game in GOG Galaxy) and run this again. Nothing was changed."
        }
        if ($On) { Copy-Item -LiteralPath $f -Destination $orig }
    }
    $vi = @($o.classPath) -contains $script:SgViJar
    $tr = @($o.classPath) -contains $script:SgTrainerJar
    if ($Pack -eq 'vi') { $vi = $On } else { $tr = $On }
    $cp = @()
    if ($vi) { $cp += $script:SgViJar }
    $cp += $script:SgGameDat
    if ($tr) { $cp += $script:SgTrainerJar }
    $o.classPath = [string[]]$cp
    if ($Pack -eq 'trainer') { $o.mainClass = $(if ($On) { $script:SgTrainerMain } else { $script:SgOriginalMain }) }
    $text = Sg-ToJson $o
    [IO.File]::WriteAllText($f, $text, (New-Object Text.UTF8Encoding($false)))
    # last pack gone and file equals the original again -> drop the .orig
    if (-not $vi -and -not $tr -and (Test-Path -LiteralPath $orig)) {
        if ((Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash -eq (Get-FileHash -LiteralPath $orig -Algorithm SHA256).Hash) { Remove-Item -LiteralPath $orig -Force }
    }
    Sg-ConfigState $Dir
}
