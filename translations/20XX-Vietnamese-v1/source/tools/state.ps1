param([string]$Out)
# state record for the 20XX save folders (hash, size). Documents resolves to OneDrive\Tai lieu on this PC.
$docs = [Environment]::GetFolderPath('MyDocuments')
$lines = New-Object System.Collections.Generic.List[string]
$lines.Add("docs=$docs")
$roots = @((Join-Path $docs '20XX'), 'C:\Users\thinh\Documents\20XX', 'C:\Users\thinh\AppData\Local\CrashRpt', 'C:\Users\thinh\AppData\Roaming\20XX', 'C:\Users\thinh\AppData\Roaming\Batterystaple Games', 'C:\Users\thinh\AppData\LocalLow\20XX', 'C:\Users\thinh\Saved Games\20XX')
foreach($r in $roots){
  if(Test-Path -LiteralPath $r){
    $lines.Add("DIR  $r")
    Get-ChildItem -LiteralPath $r -Recurse -File -Force | Sort-Object FullName | ForEach-Object {
      $h = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash
      $lines.Add("FILE $h $($_.Length) $($_.FullName)")
    }
  } else { $lines.Add("ABSENT $r") }
}
foreach($k in 'HKCU:\Software\Batterystaple Games','HKCU:\Software\Batterystaple','HKCU:\Software\20XX','HKCU:\Software\CrashRpt'){ $lines.Add("REG $k exists=$(Test-Path $k)") }
foreach($f in 'E:\EpicGames\20xxalphav64.sav','E:\20xxalphav64.sav'){ $lines.Add("FILE? $f exists=$(Test-Path $f)") }
[IO.File]::WriteAllLines($Out, $lines, (New-Object Text.UTF8Encoding $false))
"$($lines.Count) lines -> $Out"
