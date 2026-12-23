param(
    [Parameter(Mandatory=$true)][string]$In,
    [Parameter(Mandatory=$true)][string]$Out,
    [int]$X = 0,
    [int]$Y = 0,
    [int]$W = 0,
    [int]$H = 0,
    [double]$Scale = 1.0
)
Add-Type -AssemblyName System.Drawing
$src = [Drawing.Image]::FromFile($In)
if ($W -le 0) { $W = $src.Width - $X }
if ($H -le 0) { $H = $src.Height - $Y }
$dw = [int]($W * $Scale)
$dh = [int]($H * $Scale)
$bmp = New-Object Drawing.Bitmap $dw, $dh
$g = [Drawing.Graphics]::FromImage($bmp)
if ($Scale -ne 1.0) {
    $g.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
    $g.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::HighQuality
} else {
    $g.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
    $g.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::Half
}
$dst = New-Object Drawing.Rectangle 0, 0, $dw, $dh
$srcRect = New-Object Drawing.Rectangle $X, $Y, $W, $H
$g.DrawImage($src, $dst, $srcRect, [Drawing.GraphicsUnit]::Pixel)
$g.Dispose()
$bmp.Save($Out, [Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
$src.Dispose()
Write-Host "cropped $Out"
