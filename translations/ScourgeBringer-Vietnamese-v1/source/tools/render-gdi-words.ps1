param(
    [string]$Config = 'D:\Developer\ScourgeBringer-Vietnamese\work\baked-menu-vi.json',
    [string]$OutSheet = 'D:\Developer\ScourgeBringer-Vietnamese\work\gdi-menu-words.png',
    [string]$OutManifest = 'D:\Developer\ScourgeBringer-Vietnamese\work\gdi-menu-words.json',
    [string]$FontFamily = 'Tahoma',
    [float]$FontSize = 9
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing, System.Windows.Forms

$cfg = Get-Content -LiteralPath $Config -Raw -Encoding UTF8 | ConvertFrom-Json

# Cache one GDI font per (family, size, bold) combination.
$fonts = @{}
$fontMeta = @{}
function Get-WordFont([string]$Family, [float]$Size, [bool]$Bold) {
    $key = '{0}|{1}|{2}' -f $Family, $Size, $Bold
    if (-not $fonts.ContainsKey($key)) {
        $style = if ($Bold) { [Drawing.FontStyle]::Bold } else { [Drawing.FontStyle]::Regular }
        $font = New-Object Drawing.Font($Family, $Size, $style, [Drawing.GraphicsUnit]::Point)
        $lineH = $font.Height + 2

        # Bottom row occupied by a capital A (plus one) = baseline in the line box.
        $probe = New-Object Drawing.Bitmap 32, $lineH
        $pg = [Drawing.Graphics]::FromImage($probe)
        $pg.Clear([Drawing.Color]::Black)
        [Windows.Forms.TextRenderer]::DrawText($pg, 'A', $font, [Drawing.Point]::new(1, 1), [Drawing.Color]::White)
        $pg.Dispose()
        $baseline = 0
        for ($y = 0; $y -lt $lineH; $y++) {
            for ($x = 0; $x -lt 32; $x++) {
                if ($probe.GetPixel($x, $y).R -gt 0) { $baseline = $y + 1 }
            }
        }
        $probe.Dispose()

        $fonts[$key] = $font
        $fontMeta[$key] = @{ line_height = $lineH; baseline = $baseline }
    }
    return @{ font = $fonts[$key]; line_height = $fontMeta[$key].line_height; baseline = $fontMeta[$key].baseline }
}

$words = @()
foreach ($item in $cfg.items) {
    $family = if ($item.font) { [string]$item.font } else { $FontFamily }
    $size = if ($null -ne $item.size) { [float]$item.size } else { $FontSize }
    $bold = $false
    if ($null -ne $item.bold) { $bold = [bool]$item.bold }
    $fm = Get-WordFont $family $size $bold
    $measured = [Windows.Forms.TextRenderer]::MeasureText([string]$item.vi, $fm.font)
    $words += [pscustomobject]@{
        name = [string]$item.name
        text = [string]$item.vi
        w = $measured.Width + 2
        h = $fm.line_height
        baseline = $fm.baseline
        font = $family
        size = $size
        bold = $bold
        fontRef = $fm.font
    }
}

$sheetW = 1024
$maxW = ($words | Measure-Object -Property w -Maximum).Maximum
if ($maxW -gt $sheetW) { $sheetW = [int]$maxW }
$x = 0; $y = 0; $rowH = 0
foreach ($word in $words) {
    if ($x -gt 0 -and ($x + $word.w) -gt $sheetW) { $x = 0; $y += $rowH; $rowH = 0 }
    $word | Add-Member -NotePropertyName x -NotePropertyValue $x
    $word | Add-Member -NotePropertyName y -NotePropertyValue $y
    $x += $word.w
    if ($word.h -gt $rowH) { $rowH = $word.h }
}
$sheetH = $y + $rowH
if ($sheetH -lt 1) { throw 'Nothing to render.' }

$sheet = New-Object Drawing.Bitmap $sheetW, $sheetH
$g = [Drawing.Graphics]::FromImage($sheet)
$g.Clear([Drawing.Color]::Black)
foreach ($word in $words) {
    [Windows.Forms.TextRenderer]::DrawText($g, $word.text, $word.fontRef, [Drawing.Point]::new($word.x + 1, $word.y + 1), [Drawing.Color]::White)
}
$g.Dispose()
$sheet.Save($OutSheet, [Drawing.Imaging.ImageFormat]::Png)
$sheet.Dispose()
foreach ($font in $fonts.Values) { $font.Dispose() }

$manifest = [ordered]@{
    font = $FontFamily
    size_pt = $FontSize
    line_height = $words[0].h
    baseline = $words[0].baseline
    sheet = $OutSheet
    entries = @($words | ForEach-Object {
        [ordered]@{
            name = $_.name
            text = $_.text
            x = $_.x
            y = $_.y
            w = $_.w
            h = $_.h
            baseline = $_.baseline
            font = $_.font
            size = $_.size
            bold = $_.bold
        }
    })
}
$json = $manifest | ConvertTo-Json -Depth 6
[IO.File]::WriteAllText($OutManifest, $json, (New-Object Text.UTF8Encoding($false)))
Write-Host ('Rendered ' + $words.Count + ' words to ' + $OutSheet + ' (' + $sheetW + 'x' + $sheetH + '), baseline=' + $words[0].baseline)
