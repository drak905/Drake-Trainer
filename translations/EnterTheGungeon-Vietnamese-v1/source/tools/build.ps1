param([string]$Game = 'E:\002.Github\043.ReverseEngine\etg-vi\game', [string]$Out = 'E:\002.Github\043.ReverseEngine\etg-vi\build\EtGVietnamese.dll')
$ErrorActionPreference = 'Stop'
$m = Join-Path $Game 'EtG_Data\Managed'
$b = Join-Path $Game 'BepInEx\core'
New-Item -ItemType Directory -Force (Split-Path $Out) | Out-Null
$refs = @(
 "$m\mscorlib.dll","$m\System.dll","$m\System.Core.dll","$m\UnityEngine.dll","$m\UnityEngine.CoreModule.dll",
 "$m\UnityEngine.IMGUIModule.dll","$m\UnityEngine.ImageConversionModule.dll","$m\UnityEngine.TextRenderingModule.dll",
 "$m\Assembly-CSharp.dll","$m\Assembly-CSharp-firstpass.dll","$b\BepInEx.dll","$b\0Harmony.dll"
) | Where-Object { Test-Path $_ }
$ra = $refs | ForEach-Object { "/r:`"$_`"" }
$src = Get-ChildItem 'E:\002.Github\043.ReverseEngine\etg-vi\src\*.cs' | ForEach-Object { "`"$($_.FullName)`"" }
$args = @('/nologo','/noconfig','/nostdlib','/target:library','/optimize+','/debug-',"/out:`"$Out`"") + $ra + $src
& 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe' @args
if ($LASTEXITCODE -ne 0) { throw "csc failed $LASTEXITCODE" }
(Get-Item $Out).Length
