param([string]$Root,[string]$Out,[string[]]$Sub=@('data','fonts','tmx'),[switch]$Exe)
$lines = New-Object System.Collections.Generic.List[string]
foreach($s in $Sub){
  $p = Join-Path $Root $s
  Get-ChildItem -LiteralPath $p -Recurse -File | Sort-Object FullName | ForEach-Object {
    $h = (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash
    $rel = $_.FullName.Substring($Root.Length).TrimStart('\')
    $lines.Add("$h  $rel")
  }
}
if($Exe){
  $h = (Get-FileHash -LiteralPath (Join-Path $Root '20XX.exe') -Algorithm SHA256).Hash
  $lines.Add("$h  20XX.exe")
}
[IO.File]::WriteAllLines($Out, $lines)
"$($lines.Count) lines -> $Out"
