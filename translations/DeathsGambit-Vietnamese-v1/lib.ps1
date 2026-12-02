# Shared helpers for Install.ps1 / Uninstall.ps1 (Death's Gambit: Afterlife - Vietnamese v1).
# data.win has four known states. Every step is an xdelta that is checked by SHA-256 before it replaces the file.
$script:Sha = @{
    V = "C924BC2A7B98B65CF1C376750C39256974E969508194AFF32D85CA4243DC661C"   # vanilla (Epic build)
    T = "EBC3582E4C28868AA73E181BCDC313E65A3485A835D94672018DF3494F5C1530"   # trainer v4 only
    I = "CE084716F5416CF71B6D85469C96AE14054CC5ADB4423E4ABF089561D66DA5A9"   # Vietnamese only
    B = "08975B6A3C57FB8A90B7CF099E48ED0313247EA3D5E8E7DF3150449F82324576"   # Vietnamese + trainer v4
}
$script:StateName = @{ V = "vanilla"; T = "trainer v4 only"; I = "Vietnamese only"; B = "Vietnamese + trainer v4" }
$script:Edges = @{   # delta file -> source, target
    "v2i" = @("V","I"); "i2v" = @("I","V"); "v2b" = @("V","B"); "b2v" = @("B","V")
    "t2b" = @("T","B"); "b2t" = @("B","T"); "t2v" = @("T","V"); "i2b" = @("I","B"); "b2i" = @("B","I")
}
$script:FontSha = "19E72CD8D595FAE5BD74A5206F5D938512E1183D4FED7ABB1EC1BE1D7EFA5F88"

function Find-GameDir {
    param([string]$GameDir = "", [switch]$Quiet)
    if ($GameDir) { return $GameDir }
    # 1) Epic manifests
    $mdir = Join-Path $env:ProgramData "Epic\EpicGamesLauncher\Data\Manifests"
    if (Test-Path $mdir) {
        foreach ($f in Get-ChildItem $mdir -Filter *.item -ErrorAction SilentlyContinue) {
            try { $j = Get-Content $f.FullName -Raw | ConvertFrom-Json } catch { continue }
            $loc = [string]$j.InstallLocation
            if ($loc -and (($j.DisplayName -like "Death*Gambit*Afterlife*") -or ($loc -like "*DeathsGambitAfterlif*")) -and (Test-Path (Join-Path $loc "data.win"))) { return $loc }
        }
    }
    # 2) EpicGames\DeathsGambitAfterlifMUr7y (and common variants) on every drive
    foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
        foreach ($rel in @("EpicGames\DeathsGambitAfterlifMUr7y", "Epic Games\DeathsGambitAfterlife", "EpicGames\DeathsGambitAfterlife", "Program Files\Epic Games\DeathsGambitAfterlife")) {
            $c = Join-Path $d.Root $rel
            if (Test-Path (Join-Path $c "data.win")) { return $c }
        }
    }
    if ($Quiet) { return $null }
    return (Read-Host "Game folder not found automatically. Paste the full path of the Death's Gambit Afterlife folder")
}

function Get-State([string]$dataWin) {
    $h = (Get-FileHash -LiteralPath $dataWin -Algorithm SHA256).Hash
    foreach ($k in $script:Sha.Keys) { if ($script:Sha[$k] -eq $h) { return $k } }
    return $null
}

# shortest chain of delta files from state $from to state $to (breadth first)
function Get-Path([string]$from, [string]$to) {
    if ($from -eq $to) { return @() }
    $queue = New-Object System.Collections.Queue
    $queue.Enqueue(@($from, @()))
    $seen = @{ $from = $true }
    while ($queue.Count -gt 0) {
        $cur = $queue.Dequeue(); $s = $cur[0]; $p = $cur[1]
        foreach ($n in ($script:Edges.Keys | Sort-Object)) {
            if ($script:Edges[$n][0] -ne $s) { continue }
            $t = $script:Edges[$n][1]
            if ($seen[$t]) { continue }
            $np = @($p) + $n
            if ($t -eq $to) { return $np }
            $seen[$t] = $true
            $queue.Enqueue(@($t, $np))
        }
    }
    throw "No patch path from $from to $to"
}

function Invoke-Delta([string]$dataWin, [string]$name, [string]$here) {
    $xd = Join-Path $here "xdelta3.exe"
    $dl = Join-Path $here ("deltas\" + $name + ".xdelta")
    if (!(Test-Path $xd)) { throw "xdelta3.exe is missing next to this script." }
    if (!(Test-Path $dl)) { throw "$dl is missing." }
    $dst = $script:Edges[$name][1]
    $tmp = "$dataWin.patched"
    if (Test-Path $tmp) { Remove-Item -LiteralPath $tmp -Force }
    & $xd -d -B 536870912 -s $dataWin $dl $tmp
    if ($LASTEXITCODE -ne 0) { Remove-Item -LiteralPath $tmp -Force -ErrorAction SilentlyContinue; throw "xdelta failed on step $name. Your data.win was NOT modified." }
    $h = (Get-FileHash -LiteralPath $tmp -Algorithm SHA256).Hash
    if ($h -ne $script:Sha[$dst]) { Remove-Item -LiteralPath $tmp -Force -ErrorAction SilentlyContinue; throw "Hash check failed on step $name. Your data.win was NOT modified." }
    Move-Item -LiteralPath $tmp -Destination $dataWin -Force
}

function Test-GameClosed {
    if (Get-Process -Name "deathsgambit397" -ErrorAction SilentlyContinue) { throw "Death's Gambit is running. Close it first, then run this again." }
}

function Assert-DiskSpace([string]$dir) {
    $root = [IO.Path]::GetPathRoot((Resolve-Path $dir).Path)
    $free = (New-Object IO.DriveInfo($root)).AvailableFreeSpace
    if ($free -lt 1.2GB) { throw ("Not enough free disk space on {0} (need about 1.2 GB for the temporary file)." -f $root) }
}

# Run a list of states: returns final state. Backup rule: a copy named data.win.VANILLA is made ONLY while data.win is the vanilla build.
function Move-State([string]$GameDir, [string]$target, [string]$here) {
    $dataWin = Join-Path $GameDir "data.win"
    $state = Get-State $dataWin
    if (-not $state) { throw "data.win is not one of the four known builds (game updated or modified by another mod?). Use Epic 'Verify' to restore the original file, then run this again. Nothing was changed." }
    if ($state -eq $target) { Write-Host "data.win is already: $($script:StateName[$state]). Nothing to do."; return $state }
    $steps = Get-Path $state $target
    $backup = Join-Path $GameDir "data.win.VANILLA"
    if ($state -eq "V" -and !(Test-Path $backup)) {
        Write-Host "Backing up the original data.win -> data.win.VANILLA ..."
        Copy-Item -LiteralPath $dataWin -Destination $backup -Force
    }
    $i = 0
    foreach ($s in $steps) {
        $i++
        $d = $script:Edges[$s]
        Write-Host ("Step {0}/{1}: {2} -> {3} (about 30 seconds) ..." -f $i, $steps.Count, $script:StateName[$d[0]], $script:StateName[$d[1]])
        Invoke-Delta $dataWin $s $here
    }
    return (Get-State $dataWin)
}


