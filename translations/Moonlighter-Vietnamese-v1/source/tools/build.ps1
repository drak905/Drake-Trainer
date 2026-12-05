param([string]$Game = 'F:\GOGGalaxy_test\Moonlighter_vi', [string]$Out = 'E:\002.Github\043.ReverseEngine\moonlighter-vi\build\MoonlighterVietnamese.dll')
$ErrorActionPreference = 'Stop'
$m = Join-Path $Game 'Moonlighter_Data\Managed'
$b = Join-Path $Game 'BepInEx\core'
New-Item -ItemType Directory -Force (Split-Path $Out) | Out-Null
$refs = @(
 "$m\mscorlib.dll","$m\netstandard.dll","$m\System.dll","$m\System.Core.dll","$m\UnityEngine.dll","$m\UnityEngine.CoreModule.dll",
 "$m\UnityEngine.UI.dll","$m\UnityEngine.InputLegacyModule.dll","$m\UnityEngine.UIModule.dll","$m\UnityEngine.IMGUIModule.dll","$m\UnityEngine.TextRenderingModule.dll",
 "$m\Assembly-CSharp.dll","$m\Assembly-CSharp-firstpass.dll","$b\BepInEx.dll","$b\0Harmony.dll"
) | Where-Object { Test-Path $_ }
$ra = $refs | ForEach-Object { "/r:`"$_`"" }
$src = Get-ChildItem 'E:\002.Github\043.ReverseEngine\moonlighter-vi\src\*.cs' | ForEach-Object { "`"$($_.FullName)`"" }
$args = @('/nologo','/noconfig','/nostdlib','/target:library','/optimize+','/debug-',"/out:`"$Out`"") + $ra + $src
& 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe' @args
if ($LASTEXITCODE -ne 0) { throw "csc failed $LASTEXITCODE" }
(Get-Item $Out).Length
