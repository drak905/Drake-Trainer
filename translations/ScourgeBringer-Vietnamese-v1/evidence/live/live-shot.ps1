param(
    [int]$X = -1,
    [int]$Y = -1,
    [int]$Wait = 2,
    [string]$Out = 'D:\Developer\ScourgeBringer-Vietnamese\work\live-shot.png',
    [switch]$NoClick,
    [int]$RightClick = 0,
    [int]$Wheel = 0
)
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @'
using System; using System.Runtime.InteropServices;
public class LiveInput {
 [DllImport("user32.dll")] public static extern bool SetCursorPos(int X, int Y);
 [DllImport("user32.dll")] public static extern void mouse_event(uint dwFlags, uint dx, uint dy, int dwData, IntPtr dwExtraInfo);
 [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr hWnd, IntPtr hWndInsertAfter, int X, int Y, int cx, int cy, uint uFlags);
}
'@
$p = Get-Process -Name 'ScourgeBringer' -ErrorAction SilentlyContinue | Select-Object -First 1
if ($p) { [LiveInput]::SetWindowPos($p.MainWindowHandle, [IntPtr](-1), 0, 0, 0, 0, 0x0043) | Out-Null }
if (-not $NoClick -and $X -ge 0 -and $Y -ge 0) {
    [LiveInput]::SetCursorPos($X, $Y) | Out-Null
    Start-Sleep -Milliseconds 250
    if ($RightClick) {
        [LiveInput]::mouse_event(8, 0, 0, 0, [IntPtr]::Zero)
        Start-Sleep -Milliseconds 80
        [LiveInput]::mouse_event(16, 0, 0, 0, [IntPtr]::Zero)
    } else {
        [LiveInput]::mouse_event(2, 0, 0, 0, [IntPtr]::Zero)
        Start-Sleep -Milliseconds 80
        [LiveInput]::mouse_event(4, 0, 0, 0, [IntPtr]::Zero)
    }
}
if ($Wheel -ne 0) {
    [LiveInput]::mouse_event(0x0800, 0, 0, $Wheel, [IntPtr]::Zero)
}
Start-Sleep -Seconds $Wait
$b = [Windows.Forms.Screen]::PrimaryScreen.Bounds
$bmp = New-Object Drawing.Bitmap $b.Width, $b.Height
$g = [Drawing.Graphics]::FromImage($bmp)
$g.CopyFromScreen($b.Location, [Drawing.Point]::Empty, $b.Size)
$g.Dispose()
$bmp.Save($Out, [Drawing.Imaging.ImageFormat]::Png)
$bmp.Dispose()
Write-Host "saved $Out"
