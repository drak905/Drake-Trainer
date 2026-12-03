param(
    [string]$Game = "E:\EpicGames\RogueLegacy"
)

$ErrorActionPreference = "Stop"
$csc = "C:\Windows\Microsoft.NET\Framework\v4.0.30319\csc.exe"
$srcDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$pkgRoot = Split-Path -Parent $srcDir
$out = Join-Path $pkgRoot "payload"
$outMods = Join-Path $out "Mods"
New-Item -ItemType Directory -Force $out, $outMods | Out-Null

$harmony = Join-Path $outMods "Core\0Harmony.dll"
if (-not (Test-Path $harmony)) {
    $harmony = Join-Path $Game "Mods\Core\0Harmony.dll"
}

& $csc /nologo /target:library /platform:x86 /langversion:5 /optimize+ `
    /out:"$out\RLModLoader.dll" `
    "$srcDir\RLModLoader.cs"
if ($LASTEXITCODE -ne 0) { throw "RLModLoader build failed" }

& $csc /nologo /target:library /platform:x86 /langversion:5 /optimize+ `
    /r:"$Game\RogueLegacy.exe" `
    /r:"$Game\DS2DEngine.dll" `
    /r:"$Game\FNA.dll" `
    /r:"$Game\InputSystem.dll" `
    /r:"$harmony" `
    /r:"System.Drawing.dll" `
    /r:"System.Core.dll" `
    /resource:"$srcDir\vi.tsv,RogueLegacyVietnamese.vi.tsv" `
    /out:"$outMods\RogueLegacyVietnamese.dll" `
    "$srcDir\RogueLegacyVietnamese.cs"
if ($LASTEXITCODE -ne 0) { throw "RogueLegacyVietnamese build failed" }

Write-Host "Built RLModLoader.dll and Mods\RogueLegacyVietnamese.dll into $out"
