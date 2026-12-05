# Builds portable-patch\Moonlighter-Vietnamese-v1 (+ .zip + SHA256SUMS.txt) from moonlighter-vi\build, pack\, work\merged\vi.tsv
$ErrorActionPreference = 'Stop'
$root = 'E:\002.Github\043.ReverseEngine\moonlighter-vi'
$out  = 'E:\002.Github\043.ReverseEngine\portable-patch\Moonlighter-Vietnamese-v1'
$zip  = $out + '.zip'
$bep  = 'E:\002.Github\043.ReverseEngine\tools\bepinex\BepInEx_win_x64_5.4.23.3.zip'
if (Test-Path $out) { Remove-Item $out -Recurse -Force }
if (Test-Path $zip) { Remove-Item $zip -Force }
New-Item -ItemType Directory -Force "$out\payload", "$out\source\src", "$out\source\tools", "$out\source\translation" | Out-Null
foreach ($f in 'install.ps1','uninstall.ps1','Install.bat','Uninstall.bat','README.md') { Copy-Item "$root\pack\$f" "$out\$f" }
# BepInEx core (same 5.4.23.3 x64 build as the trainer pack): stock files, no config changes
$tmp = Join-Path $env:TEMP 'ml_bep_core'; if (Test-Path $tmp) { Remove-Item $tmp -Recurse -Force }
Expand-Archive $bep $tmp -Force
foreach ($r in 'winhttp.dll','doorstop_config.ini','.doorstop_version') { Copy-Item "$tmp\$r" "$out\payload\$r" -Force }
Copy-Item "$tmp\BepInEx\core" "$out\payload\BepInEx\core" -Recurse -Force
Remove-Item $tmp -Recurse -Force
# plugin + data
New-Item -ItemType Directory -Force "$out\payload\BepInEx\plugins\MoonlighterVietnamese" | Out-Null
Copy-Item "$root\build\MoonlighterVietnamese.dll" "$out\payload\BepInEx\plugins\MoonlighterVietnamese.dll"
Copy-Item "$root\work\merged\vi.tsv" "$out\payload\BepInEx\plugins\MoonlighterVietnamese\vi.tsv"
# source
Copy-Item "$root\src\*.cs" "$out\source\src\"
foreach ($f in 'build.ps1','build_chunks.py','check_chunk.py','merge.py','make_pack.ps1','TRANSLATION_BRIEF.md') { Copy-Item "$root\tools\$f" "$out\source\tools\$f" }
Copy-Item "$root\work\out\*.json" "$out\source\translation\"
# length report
$o = Get-Content "$root\work\over_max.json" -Raw -Encoding UTF8 | ConvertFrom-Json
$lines = @("Texts longer than the game's MAX (Length) hint: term, length, max, terms sharing the text") + ($o | ForEach-Object { "{0}`t{1}`t{2}`t{3}" -f $_[0], $_[1], $_[2], $_[3] })
Set-Content "$out\source\over_max.txt" $lines -Encoding UTF8
# hashes + zip
$sums = Get-ChildItem $out -Recurse -File | Where-Object { $_.Name -ne 'SHA256SUMS.txt' } | Sort-Object FullName | ForEach-Object { "{0}  {1}" -f (Get-FileHash $_.FullName -Algorithm SHA256).Hash, $_.FullName.Substring($out.Length + 1) }
Set-Content "$out\SHA256SUMS.txt" $sums -Encoding ASCII
Start-Sleep 3
Add-Type -AssemblyName System.IO.Compression.FileSystem
for ($i = 0; $i -lt 5; $i++) {
  try { if (Test-Path $zip) { Remove-Item $zip -Force }; [IO.Compression.ZipFile]::CreateFromDirectory($out, $zip, [IO.Compression.CompressionLevel]::Optimal, $false); break }
  catch { Write-Host "zip retry $i : $($_.Exception.Message)"; Start-Sleep 3 }
}
"files: " + (Get-ChildItem $out -Recurse -File | Measure-Object).Count
"zip: " + (Get-Item $zip).Length + " " + (Get-FileHash $zip -Algorithm SHA256).Hash
