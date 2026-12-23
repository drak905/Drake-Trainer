param(
    [string]$GameDir = "D:\EpicGames\BeaconPinesFlvcp",
    [string]$BepInExCore = "",
    [string]$OutDll = ""
)
$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $OutDll) {
    $OutDll = Join-Path (Split-Path -Parent $scriptDir) "payload\BepInEx\plugins\BeaconPinesVietnamese\BeaconPinesVietnamese.dll"
}
$outDir = Split-Path -Parent $OutDll
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$managed = Join-Path $GameDir "Beacon Pines_Data\Managed"
if (-not $BepInExCore) {
    $BepInExCore = Join-Path (Split-Path -Parent $scriptDir) "payload\BepInEx\core"
    if (-not (Test-Path (Join-Path $BepInExCore "BepInEx.dll"))) {
        $BepInExCore = Join-Path $scriptDir "..\..\..\trainers\55.Beacon-Pines\payload\BepInEx\core"
    }
}

$csc = "C:\Windows\Microsoft.NET\Framework\v4.0.30319\csc.exe"
$refs = @(
    "$BepInExCore\BepInEx.dll",
    "$BepInExCore\0Harmony.dll",
    "$managed\Assembly-CSharp.dll",
    "$managed\utils.dll",
    "$managed\Unity.TextMeshPro.dll",
    "$managed\UnityEngine.dll",
    "$managed\UnityEngine.CoreModule.dll",
    "$managed\UnityEngine.TextRenderingModule.dll",
    "$managed\UnityEngine.TextCoreFontEngineModule.dll",
    "$managed\UnityEngine.UIModule.dll",
    "$managed\UnityEngine.UI.dll"
) | ForEach-Object { "/r:`"$_`"" }

$srcFile = Join-Path $scriptDir "BeaconPinesVietnamese.cs"
$argsList = @("/nologo", "/target:library", "/optimize+", "/out:`"$OutDll`"") + $refs + @("`"$srcFile`"")
& $csc @argsList
if ($LASTEXITCODE -ne 0) { throw "Compilation failed with exit code $LASTEXITCODE" }
Write-Host "Built $OutDll ($((Get-Item $OutDll).Length) bytes)"
