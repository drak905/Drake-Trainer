param(
    [string]$Game = 'E:\EpicGames\CrisTales',
    [string]$Bep  = '',
    [string]$Out  = ''
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $Bep) {
    $pkgBep = Join-Path $root '..\payload\BepInEx\core'
    $repoBep = Join-Path $root '..\..\..\tools\bepinex\pkg\BepInEx\core'
    if (Test-Path -LiteralPath $pkgBep) { $Bep = $pkgBep } else { $Bep = $repoBep }
}
if (-not $Out) { $Out = Join-Path $root 'out' }

$managed = Join-Path $Game 'Cristales_Data\Managed'
if (-not (Test-Path -LiteralPath $managed)) { throw ('Managed folder not found: ' + $managed) }

$csc = 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (-not (Test-Path -LiteralPath $csc)) { throw ('csc.exe not found: ' + $csc) }

$tsv = Join-Path $root 'vi.tsv'
if (-not (Test-Path -LiteralPath $tsv)) { $tsv = Join-Path $root 'src\vi.tsv' }
if (-not (Test-Path -LiteralPath $tsv)) { throw ('Missing translation table: ' + $tsv) }

New-Item -ItemType Directory -Force $Out | Out-Null

$refs = @(
    (Join-Path $managed 'mscorlib.dll'),
    (Join-Path $managed 'netstandard.dll'),
    (Join-Path $managed 'System.dll'),
    (Join-Path $managed 'System.Core.dll'),
    (Join-Path $managed 'Assembly-CSharp.dll'),
    (Join-Path $managed 'ArticyRuntime.dll'),
    (Join-Path $managed 'MoreMountains.dll'),
    (Join-Path $managed 'Unity.TextMeshPro.dll'),
    (Join-Path $managed 'UnityEngine.dll'),
    (Join-Path $managed 'UnityEngine.CoreModule.dll'),
    (Join-Path $managed 'UnityEngine.IMGUIModule.dll'),
    (Join-Path $managed 'UnityEngine.InputLegacyModule.dll'),
    (Join-Path $managed 'UnityEngine.ScreenCaptureModule.dll'),
    (Join-Path $managed 'UnityEngine.TextCoreModule.dll'),
    (Join-Path $managed 'UnityEngine.TextRenderingModule.dll'),
    (Join-Path $managed 'UnityEngine.UI.dll'),
    (Join-Path $managed 'UnityEngine.UIModule.dll'),
    (Join-Path $Bep 'BepInEx.dll'),
    (Join-Path $Bep '0Harmony.dll')
)

$outDll = Join-Path $Out 'CrisTalesVietnamese.dll'
$rsp = Join-Path $Out 'CrisTalesVietnamese.rsp'
$srcPath = Join-Path $root 'CrisTalesVietnamese.cs'
if (-not (Test-Path -LiteralPath $srcPath)) { $srcPath = Join-Path $root 'src\CrisTalesVietnamese.cs' }

$argsList = @('/nologo', '/nostdlib+', '/target:library', '/optimize+', '/debug-', '/warn:4', '/langversion:5', ('"/out:' + $outDll + '"'), ('"/resource:' + $tsv + ',vi.tsv"'))
foreach ($r in $refs) {
    if (-not (Test-Path -LiteralPath $r)) { throw ('Missing reference: ' + $r) }
    $argsList += ('"/r:' + $r + '"')
}
$argsList += ('"' + $srcPath + '"')

$argsList | Set-Content $rsp -Encoding UTF8
$log = & cmd /c "`"$csc`" /noconfig /utf8output @`"$rsp`" 2>&1"
$log | ForEach-Object { Write-Host $_ }
if ($LASTEXITCODE -ne 0) { throw ('csc failed (' + $LASTEXITCODE + ')') }
Write-Host ('Built ' + $outDll) -ForegroundColor Green
