# Builds EtGTrainer.dll (and the test-only EtGDevTools.dll) with the .NET Framework csc against the game's own net35 libraries.
# Usage: build.ps1 -Game <game folder with BepInEx\core> [-Out <dir>]
param([string]$Game = "E:\002.Github\043.ReverseEngine\artifacts\etg\scratch-trainer", [string]$Out = "$PSScriptRoot\out")
$ErrorActionPreference = "Stop"
$csc = "C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$m = Join-Path $Game "EtG_Data\Managed"; $c = Join-Path $Game "BepInEx\core"
New-Item -ItemType Directory -Force $Out | Out-Null
$refs = @("mscorlib","System","System.Core","UnityEngine","UnityEngine.CoreModule","UnityEngine.IMGUIModule","UnityEngine.InputModule","UnityEngine.PhysicsModule","UnityEngine.ScreenCaptureModule","Assembly-CSharp","Assembly-CSharp-firstpass") | % { "/r:$m\$_.dll" }
$refs += "/r:$c\BepInEx.dll", "/r:$c\0Harmony.dll"
function Build($src, $dll) {
  & $csc /nologo /noconfig /nostdlib /target:library /optimize+ /warn:3 /out:"$Out\$dll" @refs $src
  if ($LASTEXITCODE -ne 0) { throw "build failed: $dll" }
  "{0}  {1}" -f (Get-FileHash "$Out\$dll").Hash, $dll
}
Build "$PSScriptRoot\src\EtGTrainer.cs" "EtGTrainer.dll"
if (Test-Path "$PSScriptRoot\dev\EtGDevTools.cs") { Build "$PSScriptRoot\dev\EtGDevTools.cs" "EtGDevTools.dll" }
