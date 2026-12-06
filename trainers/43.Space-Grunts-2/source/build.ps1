# Builds SpaceGrunts2Trainer.jar (Java 8 bytecode) against the game jar. No game class is copied into the jar.
$ErrorActionPreference = 'Stop'
$root = 'E:\002.Github\043.ReverseEngine\artifacts\spacegrunts2\trainer'
$game = 'E:\002.Github\043.ReverseEngine\artifacts\spacegrunts2\_scratch\sg2.jar'
$out  = Join-Path $root 'build'
if (Test-Path $out) { Remove-Item $out -Recurse -Force }
New-Item -ItemType Directory $out | Out-Null
$srcs = Get-ChildItem (Join-Path $root 'src') -Recurse -Filter *.java | ForEach-Object { $_.FullName }
& javac --release 8 -encoding UTF-8 -Xlint:-options -cp $game -d $out @srcs
if ($LASTEXITCODE -ne 0) { throw "javac failed" }
$jar = Join-Path $root 'SpaceGrunts2Trainer.jar'
if (Test-Path $jar) { Remove-Item $jar -Force }
$mf = Join-Path $root 'manifest.mf'
"Manifest-Version: 1.0`r`nMain-Class: drake.spacegrunts2.Boot`r`n" | Set-Content $mf -Encoding ascii -NoNewline
& jar cfm $jar $mf -C $out .
if ($LASTEXITCODE -ne 0) { throw "jar failed" }
Remove-Item $mf
Get-Item $jar | Select Name,Length
& jar tf $jar
