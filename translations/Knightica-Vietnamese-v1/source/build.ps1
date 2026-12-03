param(
    [string]$Game = 'E:\EpicGames\KnighticavleXT',
    [string]$Bep  = '',
    [string]$Out  = ''
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
if (-not $Bep) { $Bep = Join-Path $root '..\tools\bepinex\pkg\BepInEx\core' }
if (-not $Out) { $Out = Join-Path $root 'out' }

$managed = Join-Path $Game 'Knightica_Data\Managed'
if (-not (Test-Path -LiteralPath $managed)) { throw ('Managed folder not found: ' + $managed) }

$csc = 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe'
if (-not (Test-Path -LiteralPath $csc)) { throw ('csc.exe not found: ' + $csc) }

$tsv = Join-Path $root 'src\vi.tsv'
if (-not (Test-Path -LiteralPath $tsv)) { throw ('Missing translation table: ' + $tsv) }

New-Item -ItemType Directory -Force $Out | Out-Null

$refs = @(
    (Join-Path $managed 'mscorlib.dll'),
    (Join-Path $managed 'netstandard.dll'),
    (Join-Path $managed 'System.dll'),
    (Join-Path $managed 'System.Core.dll'),
    (Join-Path $managed 'Assembly-CSharp.dll'),
    (Join-Path $managed 'Kamgam.SettingsGenerator.dll'),
    (Join-Path $managed 'LocalizationsForSettings.dll'),
    (Join-Path $managed 'Unity.Addressables.dll'),
    (Join-Path $managed 'Unity.Localization.dll'),
    (Join-Path $managed 'Unity.ResourceManager.dll'),
    (Join-Path $managed 'Unity.TextMeshPro.dll'),
    (Join-Path $managed 'UnityEngine.dll'),
    (Join-Path $managed 'UnityEngine.CoreModule.dll'),
    (Join-Path $managed 'UnityEngine.ScreenCaptureModule.dll'),
    (Join-Path $managed 'UnityEngine.TextCoreFontEngineModule.dll'),
    (Join-Path $managed 'UnityEngine.TextRenderingModule.dll'),
    (Join-Path $managed 'UnityEngine.UI.dll'),
    (Join-Path $Bep 'BepInEx.dll'),
    (Join-Path $Bep '0Harmony.dll')
)

$outDll = Join-Path $Out 'KnighticaVietnamese.dll'
$rsp = Join-Path $Out 'KnighticaVietnamese.rsp'
$srcPath = Join-Path $root 'src\KnighticaVietnamese.cs'

$argsList = @('/nologo', '/nostdlib+', '/target:library', '/optimize+', '/debug-', '/warn:4', '/langversion:5', ('"/out:' + $outDll + '"'), ('"/resource:' + $tsv + ',vi.tsv"'))
foreach ($r in $refs) { $argsList += ('"/r:' + $r + '"') }
$argsList += ('"' + $srcPath + '"')

$argsList | Set-Content $rsp -Encoding UTF8
$log = & cmd /c "`"$csc`" /noconfig /utf8output @`"$rsp`" 2>&1"
$log | ForEach-Object { Write-Host $_ }
if ($LASTEXITCODE -ne 0) { throw ('csc failed (' + $LASTEXITCODE + ')') }
Write-Host ('Built ' + $outDll) -ForegroundColor Green
