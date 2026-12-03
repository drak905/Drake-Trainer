# Assembles portable-patch\NeonAbyss-Vietnamese-v1 (folder + zip) from the built plugin, vi.txt and the shared core.
# Layout matches the trainer pack: payload\ = core + plugin.
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$rep = Split-Path -Parent $root
$name = "NeonAbyss-Vietnamese-v1"
$pack = Join-Path $rep "portable-patch\$name"
$tools = Join-Path $rep "tools\bepinex"
$vi = Join-Path $rep "artifacts\neonabyss\vi"
& (Join-Path $root "build.ps1") | Out-Null
if (Test-Path $pack) { Remove-Item $pack -Recurse -Force }
$pl = "$pack\payload"
New-Item -ItemType Directory -Force "$pl\BepInEx", "$pl\unstripped_corlib", "$pl\BepInEx\plugins\NeonAbyssVietnamese", "$pack\source" | Out-Null
# core (same files as the trainer pack)
Copy-Item "$tools\pkg\winhttp.dll", "$tools\pkg\.doorstop_version" "$pl\" -Force
Copy-Item "$tools\pkg\BepInEx\core" "$pl\BepInEx\core" -Recurse -Force
# byte-identical to the trainer pack's file (BepInEx default ini + dll_search_path_override = unstripped_corlib)
Copy-Item "$tools\doorstop_config.neonabyss.ini" "$pl\doorstop_config.ini" -Force
Copy-Item "$tools\corlib\2018.4.21\*.dll" "$pl\unstripped_corlib\" -Force
# only the UnityEngine*.dll the game itself ships (same 29 as the trainer pack)
$gameManaged = "E:\EpicGames\NeonAbyss\NeonAbyss_Data\Managed"
foreach ($f in Get-ChildItem "$tools\unitylibs\2018.4.21" -Filter *.dll) {
  if (Test-Path (Join-Path $gameManaged $f.Name)) { Copy-Item $f.FullName "$pl\unstripped_corlib\" -Force }
}
# plugin
$pd = "$pl\BepInEx\plugins\NeonAbyssVietnamese"
Copy-Item "$root\out\NeonAbyssVietnamese.dll" "$pd\" -Force
Copy-Item "$vi\vi.txt" "$pd\vi.txt" -Force
# scripts + readme
Copy-Item "$root\pack\install.ps1", "$root\pack\uninstall.ps1", "$root\pack\Install.bat", "$root\pack\Uninstall.bat", "$root\pack\README.md" $pack -Force
# source (plugin + tools used; no game code, no decompile, no dev/test code)
Copy-Item "$root\src\NeonAbyssVietnamese.cs", "$root\src\Patches.cs", "$root\build.ps1", "$root\build_pack.ps1" "$pack\source\" -Force
Copy-Item "$vi\TRANSLATION_GUIDE.md", "$vi\tools\validate_chunk.py", "$vi\tools\merge.py", "$vi\tools\build_chunks.py", "$vi\tools\parse_i2.py" "$pack\source\" -Force
# SHA256SUMS
$lines = Get-ChildItem $pack -Recurse -File | Where-Object { $_.Name -ne "SHA256SUMS.txt" } | Sort-Object FullName | ForEach-Object {
  "{0}  {1}" -f (Get-FileHash $_.FullName -Algorithm SHA256).Hash.ToLower(), $_.FullName.Substring($pack.Length + 1).Replace("\", "/")
}
Set-Content "$pack\SHA256SUMS.txt" $lines -Encoding ASCII
# zip
$zip = "$pack.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
Add-Type -AssemblyName System.IO.Compression.FileSystem
[IO.Compression.ZipFile]::CreateFromDirectory($pack, $zip, [IO.Compression.CompressionLevel]::Optimal, $true)
# zip-vs-folder check
$tmp = Join-Path $env:TEMP "na_vi_zipcheck"
if (Test-Path $tmp) { Remove-Item $tmp -Recurse -Force }
[IO.Compression.ZipFile]::ExtractToDirectory($zip, $tmp)
$bad = 0; $n = 0
foreach ($f in Get-ChildItem $pack -Recurse -File) {
  $r = $f.FullName.Substring($pack.Length + 1)
  $z = Join-Path $tmp "$name\$r"
  $n++
  if (-not (Test-Path $z) -or (Get-FileHash $z).Hash -ne (Get-FileHash $f.FullName).Hash) { $bad++; Write-Host "MISMATCH $r" }
}
$zn = @(Get-ChildItem $tmp -Recurse -File).Count
Remove-Item $tmp -Recurse -Force
Write-Host "zip-vs-folder: $n files in folder, $zn in zip, $bad mismatches"
Write-Host "Assembled $pack"
