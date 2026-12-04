# Builds NuhVietnamese.dll with the .NET Framework csc (C# 5) against the game's own Managed libs and the BepInEx core.
# Usage: build.ps1 [-Game <game folder with BepInEx\core>] [-Out <dir>]
param([string]$Game = "E:\scratch\nuh-vi\Game", [string]$Out = "$PSScriptRoot\out")
$ErrorActionPreference = "Stop"
$csc = "C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$m = Join-Path $Game "NextUpHero_Data\Managed"; $c = Join-Path $Game "BepInEx\core"
New-Item -ItemType Directory -Force $Out | Out-Null
$refs = @("mscorlib","System","System.Core","UnityEngine","UnityEngine.UI","Assembly-CSharp","Assembly-CSharp-firstpass","TextMeshPro-1.0.55.2017.1.0b12") | % { "/r:$m\$_.dll" }
$refs += "/r:$c\BepInEx.dll", "/r:$c\0Harmony.dll"
$src = Get-ChildItem "$PSScriptRoot\src" -Filter *.cs | % { $_.FullName }
& $csc /nologo /noconfig /nostdlib /target:library /optimize+ /warn:3 /out:"$Out\NuhVietnamese.dll" @refs $src
if ($LASTEXITCODE -ne 0) { throw "build failed" }
"{0}  NuhVietnamese.dll {1} bytes" -f (Get-FileHash "$Out\NuhVietnamese.dll").Hash, (Get-Item "$Out\NuhVietnamese.dll").Length
