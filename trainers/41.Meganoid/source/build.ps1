param([string]$GameJar = 'E:\GOGGalaxy\Meganoid\Meganoid.jar')
# Builds MeganoidTrainer.jar (Java 17 bytecode, so the game's bundled Java 17 runtime can load it).
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$out = Join-Path $root 'build'
if (Test-Path $out) { Remove-Item -Recurse -Force $out }
New-Item -ItemType Directory -Force $out | Out-Null
$srcs = Get-ChildItem (Join-Path $root 'src') -Recurse -Filter *.java | ForEach-Object FullName
& javac --release 17 -encoding UTF-8 -Xlint:all -cp $GameJar -d $out $srcs
if ($LASTEXITCODE -ne 0) { throw 'javac failed' }
$jar = Join-Path $root 'MeganoidTrainer.jar'
if (Test-Path $jar) { Remove-Item $jar }
& jar --create --file $jar -C $out .
if ($LASTEXITCODE -ne 0) { throw 'jar failed' }
Get-FileHash $jar -Algorithm SHA256 | Select-Object Hash, Path
