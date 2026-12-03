# Builds the Neon Abyss Vietnamese plugin with the .NET Framework C# compiler (no SDK needed).
# Usage: .\build.ps1 [-Dev]   -> out\NeonAbyssVietnamese.dll (release) or out\NeonAbyssVietnamese.dev.dll (-Dev, with the test helper)
param([switch]$Dev, [string]$Game = "E:\EpicGames\NeonAbyss")
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$Bep = Join-Path $root "..\tools\bepinex\pkg\BepInEx\core"
$Out = Join-Path $root "out"
$csc = "C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$m = Join-Path $Game "NeonAbyss_Data\Managed"
New-Item -ItemType Directory -Force $Out | Out-Null
$refs = Get-ChildItem $m -Filter *.dll | Where-Object {
    $_.Name -in @("Assembly-CSharp.dll","Assembly-CSharp-firstpass.dll","Unity.TextMeshPro.dll") -or $_.Name -like "UnityEngine*.dll"
} | ForEach-Object { "/r:" + $_.FullName }
$refs += "/r:" + (Join-Path $Bep "BepInEx.dll")
$refs += "/r:" + (Join-Path $Bep "0Harmony.dll")
$name = if ($Dev) { "NeonAbyssVietnamese.dev" } else { "NeonAbyssVietnamese" }
$srcs = @((Join-Path $root "src\NeonAbyssVietnamese.cs"))
$more = Get-ChildItem (Join-Path $root "src") -Filter *.cs | Where-Object { $_.Name -notin @("NeonAbyssVietnamese.cs","DevControl.cs") } | ForEach-Object { $_.FullName }
$srcs += $more
if ($Dev) { $srcs += (Join-Path $root "src\DevControl.cs") }
$a = @("/nologo","/target:library","/optimize+","/debug-","/warn:4","/langversion:5","/utf8output","/out:$Out\$name.dll")
if ($Dev) { $a += "/define:DEV" }
$a += ($refs | ForEach-Object { '"' + $_ + '"' })
$a += ($srcs | ForEach-Object { '"' + $_ + '"' })
$rsp = Join-Path $Out "$name.rsp"
$a | Set-Content $rsp -Encoding UTF8
$log = & cmd /c "`"$csc`" /noconfig @`"$rsp`" 2>&1"
$log | ForEach-Object { Write-Host $_ }
if ($LASTEXITCODE -ne 0) { throw "csc failed ($LASTEXITCODE)" }
Write-Host "Built $Out\$name.dll"

