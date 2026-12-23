param(
    [string]$GameDir = "D:\EpicGames\BeaconPinesFlvcp",
    [string]$BepInExCore = "",
    [string]$OutDll = ""
)
$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $OutDll) {
    $OutDll = Join-Path (Split-Path -Parent $scriptDir) "payload\BepInEx\plugins\BeaconPinesTrainer.dll"
}
$outDir = Split-Path -Parent $OutDll
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$managed = Join-Path $GameDir "Beacon Pines_Data\Managed"
if (-not $BepInExCore) {
    $BepInExCore = Join-Path (Split-Path -Parent $scriptDir) "payload\BepInEx\core"
}

$csc = "C:\Windows\Microsoft.NET\Framework\v4.0.30319\csc.exe"
if (-not (Test-Path $csc)) { throw "csc.exe not found at $csc" }

$refs = @(
    "$BepInExCore\BepInEx.dll",
    "$BepInExCore\0Harmony.dll",
    "$managed\Assembly-CSharp.dll",
    "$managed\Assembly-CSharp-firstpass.dll",
    "$managed\utils.dll",
    "$managed\lukascript_parser_core.dll",
    "$managed\Google.Protobuf.dll",
    "$managed\Unity.InputSystem.dll",
    "$managed\Unity.TextMeshPro.dll",
    "$managed\UnityEngine.dll",
    "$managed\UnityEngine.CoreModule.dll",
    "$managed\UnityEngine.IMGUIModule.dll",
    "$managed\UnityEngine.TextRenderingModule.dll",
    "$managed\UnityEngine.TextCoreFontEngineModule.dll",
    "$managed\UnityEngine.UIModule.dll",
    "$managed\UnityEngine.UI.dll",
    "$managed\UnityEngine.PhysicsModule.dll",
    "$managed\UnityEngine.Physics2DModule.dll",
    "$managed\UnityEngine.InputLegacyModule.dll"
) | ForEach-Object { "/r:`"$_`"" }

$srcFile = Join-Path $scriptDir "BeaconPinesTrainer.cs"
$argsList = @("/nologo", "/target:library", "/optimize+", "/out:`"$OutDll`"") + $refs + @("`"$srcFile`"")
& $csc @argsList
if ($LASTEXITCODE -ne 0) { throw "Compilation failed with exit code $LASTEXITCODE" }
Write-Host "Built $OutDll ($((Get-Item $OutDll).Length) bytes)"
