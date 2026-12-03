# Builds NeonAbyssTrainer.dll with the .NET Framework C# compiler (no SDK needed).
# Usage: .\build.ps1 [-Game "E:\EpicGames\NeonAbyss"]
# Inside the portable pack the libraries are in ..\payload:  .\build.ps1 -Bep ..\payload\BepInEx\core -UnityLibs ..\payload\unstripped_corlib -Corlib ..\payload\unstripped_corlib
param(
    [string]$Game = "E:\EpicGames\NeonAbyss",
    [string]$Bep = "",
    [string]$UnityLibs = "",
    [string]$Corlib = "",
    [string]$Out = ""
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $Bep) { $Bep = Join-Path $root "..\tools\bepinex\pkg\BepInEx\core" }
if (-not $UnityLibs) { $UnityLibs = Join-Path $root "..\tools\bepinex\unitylibs\2018.4.21" }
if (-not $Corlib) { $Corlib = Join-Path $root "..\tools\bepinex\corlib\2018.4.21" }
if (-not $Out) { $Out = Join-Path $root "out" }
$csc = Join-Path $env:WINDIR "Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$m = Join-Path $Game "NeonAbyss_Data\Managed"
New-Item -ItemType Directory -Force $Out | Out-Null
# game code + third-party dlls from the game, Unity modules from the unstripped 2018.4.21 set (the game's own are stripped)
$refs = @()
foreach ($f in Get-ChildItem $m -Filter *.dll) {
    if ($f.Name -like "UnityEngine*" -or $f.Name -in @("mscorlib.dll","System.dll","System.Core.dll")) { continue }
    $refs += "/r:" + $f.FullName
}
foreach ($f in Get-ChildItem $UnityLibs -Filter "UnityEngine*.dll") { $refs += "/r:" + $f.FullName }
foreach ($n in "mscorlib.dll","System.dll","System.Core.dll") { $p = Join-Path $Corlib $n; if (Test-Path $p) { $refs += "/r:" + $p } }
$refs += "/r:" + (Join-Path $Bep "BepInEx.dll")
$refs += "/r:" + (Join-Path $Bep "0Harmony.dll")
$a = @("/nologo", "/nostdlib+", "/target:library", "/optimize+", "/langversion:5", "/warn:3", "/out:$Out\NeonAbyssTrainer.dll") + ($refs | ForEach-Object { '"' + $_ + '"' }) + ('"' + (Join-Path $root "src\NeonAbyssTrainer.cs") + '"')
$rsp = Join-Path $Out "build.rsp"; $a | Set-Content $rsp -Encoding UTF8
$log = & cmd /c "`"$csc`" /noconfig @`"$rsp`" 2>&1"
$log | ForEach-Object { Write-Host $_ }
if ($LASTEXITCODE -ne 0) { throw "csc failed ($LASTEXITCODE)" }
Write-Host "Built $Out\NeonAbyssTrainer.dll"
