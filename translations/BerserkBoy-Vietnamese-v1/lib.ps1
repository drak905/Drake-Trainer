# Shared helpers for Install.ps1 / Uninstall.ps1 (Berserk Boy - Vietnamese v1).
# Four game files change. Every one is hash checked before it is touched and after it is written.
$script:ExeSha = "970FDEFD98F9C826530BDA9C9115EF34B80F2756B27AA847C02B672946CE19EC"
$script:Files = @(
    @{ Name = "data.win";            Mode = "delta"; Van = "B9F904E3414563AE200EFA92C8305AACFBA02B161C710294526001BBAD5FDDD4";            Vi = "DAAE41B2BCD805155217DDA0C7C26C4814C0D611BEAD1D9B4D2E1EC77EA5D346" },
    @{ Name = "loc_all.csv";         Mode = "copy";  Van = "D58B2C1B5EDA0AFD0C43F0CD4E644E0039D78B1A073D03709E87DC5116D27387";         Vi = "AB6130B590BFFFD072AED8CAFC987DDBC04269F631247EC37DF160A5E8FC71C2" },
    @{ Name = "tg_text_ch_0.yytex";  Mode = "copy";  Van = "AD1AD24AAD202FAFAA09386B76580E1F003906D252E213BC090D5810BB4BF256";  Vi = "C7BB75E5E4B0EC2E7AB9804557EB831D7886A6C20EB53953E99DE844B54C4D06" },
    @{ Name = "tg_text_ch_1.yytex";  Mode = "copy";  Van = "4D790CDEFD2076004CD3BB56E8277E785AD9030BDA24A5E6E0025DE860CA1B4E";  Vi = "0B205E0C5DAD9638C3C7DBD49F6A6310C3A8C81802D07FDEE2F6807FF24D47AE" }
)
$script:BackupDirName = "VietnamesePatch_backup"
$script:ExeName = "BERSERK BOY.exe"

function Get-Sha([string]$p) { return (Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash }

function Find-GameDir {
    param([string]$GameDir = "", [string]$Here = "", [switch]$Quiet)
    if ($GameDir) { return $GameDir }
    $cands = New-Object System.Collections.ArrayList
    if ($Here) { [void]$cands.Add($Here); [void]$cands.Add((Split-Path -Parent $Here)) }
    foreach ($k in @("HKLM:\SOFTWARE\WOW6432Node\GOG.com\Games\1372090895", "HKLM:\SOFTWARE\GOG.com\Games\1372090895")) {
        try { $p = (Get-ItemProperty -LiteralPath $k -ErrorAction Stop).path; if ($p) { [void]$cands.Add($p) } } catch {}
    }
    foreach ($d in (Get-PSDrive -PSProvider FileSystem | Where-Object { $_.Root -match '^[A-Za-z]:\\$' })) {
        foreach ($rel in @("GOGGalaxy\BerserkBoy_Release", "GOG Games\Berserk Boy", "GOG Galaxy\Games\Berserk Boy", "Program Files (x86)\GOG Galaxy\Games\Berserk Boy", "Games\Berserk Boy")) {
            [void]$cands.Add((Join-Path $d.Root $rel))
        }
    }
    foreach ($c in $cands) { if ($c -and (Test-Path -LiteralPath (Join-Path $c $script:ExeName))) { return $c } }
    if ($Quiet) { return $null }
    return (Read-Host "Game folder not found automatically. Paste the full path of the Berserk Boy folder (the one with BERSERK BOY.exe)")
}

function Test-GameClosed([string]$GameDir) {
    $full = [IO.Path]::GetFullPath($GameDir).TrimEnd('\') + '\'
    foreach ($p in @(Get-Process -Name "BERSERK BOY" -ErrorAction SilentlyContinue)) {
        $path = $null
        try { $path = $p.Path } catch {}
        if (-not $path -or $path.StartsWith($full, [StringComparison]::OrdinalIgnoreCase)) { throw "Berserk Boy is running from this folder. Close it first, then run this again." }
    }
}

function Assert-GameBuild([string]$GameDir) {
    $exe = Join-Path $GameDir $script:ExeName
    if (!(Test-Path -LiteralPath $exe)) { throw "$($script:ExeName) not found in $GameDir" }
    if ((Get-Sha $exe) -ne $script:ExeSha) { throw "BERSERK BOY.exe is not the build this pack was made for (game updated?). Nothing was changed." }
}

function Assert-DiskSpace([string]$dir) {
    $root = [IO.Path]::GetPathRoot((Resolve-Path -LiteralPath $dir).Path)
    $free = (New-Object IO.DriveInfo($root)).AvailableFreeSpace
    if ($free -lt 1.3GB) { throw ("Not enough free disk space on {0} (need about 1.3 GB for the temporary data.win)." -f $root) }
}

# state of one file: V (original), I (Vietnamese), or $null (unknown)
function Get-FileState($f, [string]$GameDir) {
    $p = Join-Path $GameDir $f.Name
    if (!(Test-Path -LiteralPath $p)) { return $null }
    $h = Get-Sha $p
    if ($h -eq $f.Van) { return "V" }
    if ($h -eq $f.Vi) { return "I" }
    return $null
}

function Get-AllStates([string]$GameDir) {
    $res = @{}
    foreach ($f in $script:Files) {
        $s = Get-FileState $f $GameDir
        if (-not $s) { throw "$($f.Name) is neither the original nor the Vietnamese file (game updated, or changed by another mod). Use GOG Galaxy 'Verify / Repair' to restore the original, then run this again. Nothing was changed." }
        $res[$f.Name] = $s
    }
    return $res
}

function Invoke-Delta([string]$src, [string]$deltaFile, [string]$out, [string]$expectSha, [string]$here) {
    $xd = Join-Path $here "xdelta3.exe"
    if (!(Test-Path -LiteralPath $xd)) { throw "xdelta3.exe is missing next to this script." }
    if (!(Test-Path -LiteralPath $deltaFile)) { throw "$deltaFile is missing." }
    if (Test-Path -LiteralPath $out) { Remove-Item -LiteralPath $out -Force }
    & $xd -d -B 536870912 -s $src $deltaFile $out
    if ($LASTEXITCODE -ne 0) { Remove-Item -LiteralPath $out -Force -ErrorAction SilentlyContinue; throw "xdelta failed. Nothing was changed." }
    if ((Get-Sha $out) -ne $expectSha) { Remove-Item -LiteralPath $out -Force -ErrorAction SilentlyContinue; throw "Hash check failed on the new data.win. Nothing was changed." }
}

# Move every file to the target state ("I" or "V"). All new files are built and verified as *.tmp first, then swapped in.
function Move-All([string]$GameDir, [string]$target, [string]$here) {
    $states = Get-AllStates $GameDir
    $backup = Join-Path $GameDir $script:BackupDirName
    $todo = @($script:Files | Where-Object { $states[$_.Name] -ne $target })
    if ($todo.Count -eq 0) { Write-Host "Everything is already in the wanted state. Nothing to do."; return }
    $tmps = @()
    try {
        foreach ($f in $todo) {
            $cur = Join-Path $GameDir $f.Name
            $tmp = "$cur.vitmp"
            $tmps += $tmp
            $wantSha = if ($target -eq "I") { $f.Vi } else { $f.Van }
            if ($target -eq "I") {
                # keep the original of the small files (data.win is restored with a delta, not a copy)
                if ($f.Mode -eq "copy") {
                    if (!(Test-Path -LiteralPath $backup)) { New-Item -ItemType Directory -Path $backup | Out-Null }
                    $bk = Join-Path $backup $f.Name
                    if (!(Test-Path -LiteralPath $bk)) {
                        Copy-Item -LiteralPath $cur -Destination $bk -Force
                        if ((Get-Sha $bk) -ne $f.Van) { Remove-Item -LiteralPath $bk -Force; throw "Backup of $($f.Name) failed the hash check. Nothing was changed." }
                    }
                }
            }
            Write-Host "Preparing $($f.Name) ..."
            if ($f.Mode -eq "delta") {
                $dn = if ($target -eq "I") { "v2i.xdelta" } else { "i2v.xdelta" }
                Invoke-Delta $cur (Join-Path $here ("deltas\" + $dn)) $tmp $wantSha $here
            } else {
                $src = if ($target -eq "I") { Join-Path $here ("files\" + $f.Name) } else { Join-Path $backup $f.Name }
                if (!(Test-Path -LiteralPath $src)) { throw "Source file missing: $src. For Uninstall use GOG Galaxy 'Verify / Repair' if the backup folder was deleted. Nothing was changed." }
                Copy-Item -LiteralPath $src -Destination $tmp -Force
                if ((Get-Sha $tmp) -ne $wantSha) { throw "Hash check failed for $($f.Name) ($src is damaged). Nothing was changed." }
            }
        }
        foreach ($f in $todo) {
            $cur = Join-Path $GameDir $f.Name
            Move-Item -LiteralPath "$cur.vitmp" -Destination $cur -Force
        }
    } finally {
        foreach ($t in $tmps) { if (Test-Path -LiteralPath $t) { Remove-Item -LiteralPath $t -Force -ErrorAction SilentlyContinue } }
    }
    # final check
    $after = Get-AllStates $GameDir
    foreach ($f in $script:Files) { if ($after[$f.Name] -ne $target) { throw "$($f.Name) is not in the wanted state after the swap. Run the script again." } }
}
