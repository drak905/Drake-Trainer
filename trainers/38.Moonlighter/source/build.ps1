# Builds MoonlighterTrainer.dll (and the test-only MoonlighterDevTools.dll) with the .NET Framework csc against the game's own libraries.
# Usage: build.ps1 -Game <game folder with BepInEx\core> [-Out <dir>]
param([string]$Game = "F:\GOGGalaxy_test\Moonlighter", [string]$Out = "$PSScriptRoot\out")
$ErrorActionPreference = "Stop"
$csc = "C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$m = Join-Path $Game "Moonlighter_Data\Managed"; $c = Join-Path $Game "BepInEx\core"
New-Item -ItemType Directory -Force $Out | Out-Null
$names = @("mscorlib","System","System.Core","netstandard","UnityEngine","UnityEngine.CoreModule","UnityEngine.IMGUIModule","UnityEngine.InputLegacyModule","UnityEngine.PhysicsModule","UnityEngine.Physics2DModule","UnityEngine.UI","UnityEngine.ScreenCaptureModule","UnityEngine.ImageConversionModule","UnityEngine.AnimationModule","Assembly-CSharp","Assembly-CSharp-firstpass")
$refs = $names | ? { Test-Path "$m\$_.dll" } | % { "/r:$m\$_.dll" }
$refs += "/r:$c\BepInEx.dll", "/r:$c\0Harmony.dll"
function Build($src, $dll) {
  & $csc /nologo /noconfig /nostdlib /codepage:65001 /target:library /optimize+ /warn:3 /out:"$Out\$dll" @refs $src
  if ($LASTEXITCODE -ne 0) { throw "build failed: $dll" }
  "{0}  {1}" -f (Get-FileHash "$Out\$dll").Hash, $dll
}
Build "$PSScriptRoot\src\MoonlighterTrainer.cs" "MoonlighterTrainer.dll"
if (Test-Path "$PSScriptRoot\dev\MoonlighterDevTools.cs") { Build "$PSScriptRoot\dev\MoonlighterDevTools.cs" "MoonlighterDevTools.dll" }
