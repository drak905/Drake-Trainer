# Builds payload\DrakeTrainer.js from src\DrakeTrainer.src.js: every non-ASCII character becomes a \uXXXX escape,
# so the file is plain ASCII and loads the same whatever encoding NW.js assumes. Checks the syntax with node when found.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$src = Join-Path $root 'src\DrakeTrainer.src.js'
$out = Join-Path $root 'payload\DrakeTrainer.js'
New-Item -ItemType Directory -Force (Split-Path $out) | Out-Null
$t = [IO.File]::ReadAllText($src, [Text.Encoding]::UTF8)
$sb = New-Object Text.StringBuilder
foreach ($ch in $t.ToCharArray()) { if ([int]$ch -gt 126) { [void]$sb.AppendFormat('\u{0:x4}', [int]$ch) } else { [void]$sb.Append($ch) } }
$text = $sb.ToString().Replace("`r`n", "`n")
[IO.File]::WriteAllText($out, $text, (New-Object Text.UTF8Encoding($false)))
Copy-Item (Join-Path $root 'src\DrakeTrainer.ini') (Join-Path $root 'payload\DrakeTrainer.ini') -Force
$bad = [regex]::Matches($text, '[^\x09\x0a\x20-\x7e]').Count
"built $out ($((Get-Item $out).Length) bytes), non-ASCII left: $bad"
$node = Get-Command node -ErrorAction SilentlyContinue
if ($node) { & node --check $out; "node --check exit $LASTEXITCODE" } else { "node not found: syntax not checked here" }
