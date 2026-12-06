param([string]$Game = "E:\GOGGalaxy\Duck Paradox")
$ErrorActionPreference = "Stop"
$here = Split-Path -Parent $MyInvocation.MyCommand.Path

$cscCandidates = @(
    "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\Roslyn\csc.exe",
    "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\Roslyn\csc.exe",
    "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\Roslyn\csc.exe",
    "C:\Program Files\Microsoft Visual Studio\2022\Professional\MSBuild\Current\Bin\Roslyn\csc.exe",
    "C:\Program Files\Microsoft Visual Studio\2022\Enterprise\MSBuild\Current\Bin\Roslyn\csc.exe"
)
$csc = $cscCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $csc) { throw "Visual Studio 2022 Roslyn csc.exe not found (needed for C# latest + /nostdlib+)." }

$mgd = Join-Path $Game "Duck Paradox_Data\Managed"
if (-not (Test-Path "$mgd\Assembly-CSharp.dll")) { throw "Managed folder not found: $mgd" }

$bep = Join-Path $Game "BepInEx\core"
if (-not (Test-Path "$bep\BepInEx.dll")) {
    $bep = Join-Path (Split-Path -Parent $here) "payload\BepInEx\core"
}
if (-not (Test-Path "$bep\BepInEx.dll")) { throw "BepInEx\core not found in -Game or ..\payload\BepInEx\core" }

$outDir = Join-Path $here "bin"
New-Item -ItemType Directory -Force $outDir | Out-Null

$refs = @(
    "$mgd\mscorlib.dll",
    "$mgd\netstandard.dll",
    "$mgd\System.dll",
    "$mgd\System.Core.dll",
    "$bep\BepInEx.dll",
    "$bep\0Harmony.dll",
    "$mgd\Assembly-CSharp.dll",
    "$mgd\UnityEngine.dll",
    "$mgd\UnityEngine.CoreModule.dll",
    "$mgd\UnityEngine.GridModule.dll",
    "$mgd\UnityEngine.IMGUIModule.dll",
    "$mgd\UnityEngine.InputLegacyModule.dll",
    "$mgd\UnityEngine.Physics2DModule.dll",
    "$mgd\UnityEngine.TextRenderingModule.dll",
    "$mgd\UnityEngine.TilemapModule.dll",
    "$mgd\Unity.InputSystem.dll",
    "$mgd\Unity.TextMeshPro.dll"
) | ForEach-Object { "/r:$_" }

& $csc /nologo /nostdlib+ /noconfig /target:library /optimize+ /langversion:latest `
    "/out:$outDir\DuckParadoxTrainer.dll" `
    @refs `
    (Join-Path $here "TrainerPlugin.cs")
if ($LASTEXITCODE -ne 0) { throw "csc failed with $LASTEXITCODE" }
Write-Host "Built:" (Get-Item "$outDir\DuckParadoxTrainer.dll").FullName "($( (Get-Item "$outDir\DuckParadoxTrainer.dll").Length ) bytes)"
