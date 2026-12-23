param(
    [string]$Game = "D:\EpicGames\DungeonClawlerm2nTm",
    [string]$OutDll = ""
)
$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $OutDll) {
    $OutDll = Join-Path (Split-Path -Parent $scriptDir) "payload\BepInEx\plugins\DungeonClawlerVietnamese\DungeonClawlerVietnamese.dll"
}
$outDir = Split-Path -Parent $OutDll
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$managed = Join-Path $Game "Dungeon Clawler_Data\Managed"
$core = Join-Path $Game "BepInEx\core"
if (-not (Test-Path (Join-Path $core "BepInEx.dll"))) {
    $core = Join-Path (Split-Path -Parent $scriptDir) "payload\BepInEx\core"
}

$csc = "C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$refs = @(
    "$core\BepInEx.dll",
    "$core\0Harmony.dll",
    "$managed\DungeonClawler.dll",
    "$managed\L2Localization.dll",
    "$managed\Unity.TextMeshPro.dll",
    "$managed\UnityEngine.dll",
    "$managed\UnityEngine.CoreModule.dll",
    "$managed\UnityEngine.TextCoreFontEngineModule.dll",
    "$managed\UnityEngine.TextCoreTextEngineModule.dll",
    "$managed\UnityEngine.TextRenderingModule.dll",
    "$managed\UnityEngine.UI.dll",
    "$managed\Sirenix.Serialization.dll",
    "$managed\netstandard.dll"
) | ForEach-Object { "/r:`"$_`"" }

$srcFile = Join-Path $scriptDir "DungeonClawlerVietnamese.cs"
$argsList = @("/nologo", "/target:library", "/optimize+", "/out:`"$OutDll`"") + $refs + @("`"$srcFile`"")
& $csc @argsList
if ($LASTEXITCODE -ne 0) { throw "Compilation failed with exit code $LASTEXITCODE" }
Write-Host "Built $OutDll ($((Get-Item $OutDll).Length) bytes)"
