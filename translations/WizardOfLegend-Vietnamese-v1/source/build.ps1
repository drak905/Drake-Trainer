# Builds the Wizard of Legend Vietnamese plugin with the .NET Framework C# compiler (no SDK needed).
# Usage: .\build.ps1 [-Dev]   -> out\WolVietnamese.dll (release) or out\WolVietnamese.dev.dll (-Dev, with the test helper)
param([switch]$Dev, [string]$Game = "F:\EpicGames\WizardofLegend")
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$Bep = Join-Path $root "..\payload\bepinex\BepInEx\core"
$Out = Join-Path $root "out"
$csc = "C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe"
$m = Join-Path $Game "Wizard of Legend_Data\Managed"
New-Item -ItemType Directory -Force $Out | Out-Null
$refs = Get-ChildItem $m -Filter *.dll | Where-Object {
    $_.Name -in @("mscorlib.dll","netstandard.dll","System.dll","System.Core.dll","Assembly-CSharp.dll","Assembly-CSharp-firstpass.dll") -or $_.Name -like "UnityEngine*.dll"
} | ForEach-Object { "/r:" + $_.FullName }
$refs += "/r:" + (Join-Path $Bep "BepInEx.dll")
$refs += "/r:" + (Join-Path $Bep "0Harmony.dll")
$name = if ($Dev) { "WolVietnamese.dev" } else { "WolVietnamese" }
$srcs = @((Join-Path $root "src\WolVietnamese.cs"))
if ($Dev) { $srcs += (Join-Path $root "src\DevControl.cs") }
$a = @("/nologo","/nostdlib+","/target:library","/optimize+","/debug-","/warn:4","/langversion:5","/out:$Out\$name.dll")
if ($Dev) { $a += "/define:DEV" }
$a += ($refs | ForEach-Object { '"' + $_ + '"' })
$a += ($srcs | ForEach-Object { '"' + $_ + '"' })
$rsp = Join-Path $Out "$name.rsp"
$a | Set-Content $rsp -Encoding UTF8
$log = & cmd /c "`"$csc`" /noconfig /utf8output @`"$rsp`" 2>&1"
$log | ForEach-Object { Write-Host $_ }
if ($LASTEXITCODE -ne 0) { throw "csc failed ($LASTEXITCODE)" }
Write-Host "Built $Out\$name.dll"

