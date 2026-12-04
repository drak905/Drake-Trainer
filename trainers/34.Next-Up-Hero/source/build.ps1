# Builds NuhTrainer.dll (and test-only NuhDev.dll / gate probe) with the .NET Framework csc against the game's own Managed libs.
# Usage: build.ps1 [-Game <game folder with BepInEx\core>] [-Out <dir>] [-Only gate|trainer|dev]
param([string]$Game = "E:\scratch\nuh-trainer", [string]$Out = "$PSScriptRoot\out", [string]$Only = "")
$ErrorActionPreference = "Stop"
$csc = "C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$m = Join-Path $Game "NextUpHero_Data\Managed"; $c = Join-Path $Game "BepInEx\core"
New-Item -ItemType Directory -Force $Out | Out-Null
$refs = @("mscorlib","System","System.Core","UnityEngine","UnityEngine.UI","Assembly-CSharp","Assembly-CSharp-firstpass","Photon3Unity3D","TextMeshPro-1.0.55.2017.1.0b12") | % { "/r:$m\$_.dll" }
$refs += "/r:$c\BepInEx.dll", "/r:$c\0Harmony.dll"
function Build($src, $dll) {
  & $csc /nologo /noconfig /nostdlib /codepage:65001 /target:library /optimize+ /warn:3 /out:"$Out\$dll" @refs $src
  if ($LASTEXITCODE -ne 0) { throw "build failed: $dll" }
  "{0}  {1}" -f (Get-FileHash "$Out\$dll").Hash, $dll
}
if (($Only -eq "" -or $Only -eq "gate") -and (Test-Path "$PSScriptRoot\gate\NuhProbe.cs")) { Build "$PSScriptRoot\gate\NuhProbe.cs" "NuhProbe.dll" }
if (($Only -eq "" -or $Only -eq "trainer") -and (Test-Path "$PSScriptRoot\src\NuhTrainer.cs")) { Build "$PSScriptRoot\src\NuhTrainer.cs" "NuhTrainer.dll" }
if (($Only -eq "" -or $Only -eq "dev") -and (Test-Path "$PSScriptRoot\dev\NuhDev.cs")) { Build "$PSScriptRoot\dev\NuhDev.cs" "NuhDev.dll" }
