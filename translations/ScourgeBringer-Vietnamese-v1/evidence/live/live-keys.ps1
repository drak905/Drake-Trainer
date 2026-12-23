param(
    [string]$Keys = '',
    [int]$Wait = 2,
    [int]$X = -1,
    [int]$Y = -1,
    [switch]$Click,
    [switch]$Right,
    [switch]$Focus
)
Add-Type @'
using System; using System.Runtime.InteropServices;
public class FocusGame {
 [DllImport("user32.dll")] public static extern void keybd_event(byte bVk, byte bScan, uint dwFlags, UIntPtr dwExtraInfo);
 [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr hWnd);
 [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
 [DllImport("user32.dll")] public static extern bool BringWindowToTop(IntPtr hWnd);
 [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);
 [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr hWnd, out uint pid);
 [DllImport("user32.dll")] public static extern bool AttachThreadInput(uint idAttach, uint idAttachTo, bool fAttach);
 [DllImport("kernel32.dll")] public static extern uint GetCurrentThreadId();
 [DllImport("user32.dll")] public static extern bool SetCursorPos(int X, int Y);
 [DllImport("user32.dll")] public static extern void mouse_event(uint dwFlags, uint dx, uint dy, uint dwData, IntPtr dwExtraInfo);
 [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
 [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint uCode, uint uMapType);
 public static void Send(byte vk, bool up, bool extended) {
   byte scan = (byte)MapVirtualKey(vk, 0);
   uint flags = (up ? 2u : 0u) | (extended ? 1u : 0u);
   keybd_event(vk, scan, flags, UIntPtr.Zero);
 }
 public static void Focus(IntPtr hWnd) {
   uint pid;
   uint fgThread = GetWindowThreadProcessId(GetForegroundWindow(), out pid);
   uint targetThread = GetWindowThreadProcessId(hWnd, out pid);
   uint me = GetCurrentThreadId();
   AttachThreadInput(me, fgThread, true);
   AttachThreadInput(me, targetThread, true);
   ShowWindow(hWnd, 9);
   BringWindowToTop(hWnd);
   SetForegroundWindow(hWnd);
   AttachThreadInput(me, targetThread, false);
   AttachThreadInput(me, fgThread, false);
 }
}
'@
$p = Get-Process -Name 'ScourgeBringer' -ErrorAction Stop | Select-Object -First 1
[FocusGame]::SetProcessDPIAware() | Out-Null
[FocusGame]::Focus($p.MainWindowHandle)
Start-Sleep -Milliseconds 500
Write-Host ('foreground=' + [FocusGame]::GetForegroundWindow() + ' game=' + $p.MainWindowHandle)
function Tap([byte]$vk, [int]$hold = 70) {
    $ext = ($vk -ge 0x21 -and $vk -le 0x28) -or $vk -eq 0x2D -or $vk -eq 0x24 -or $vk -eq 0x23 -or $vk -eq 0x90
    [FocusGame]::Send($vk, $false, $ext)
    Start-Sleep -Milliseconds $hold
    [FocusGame]::Send($vk, $true, $ext)
    Start-Sleep -Milliseconds 220
}
if ($Keys) {
    foreach ($k in $Keys.Split(',')) {
        $hold = 70
        $name = $k.Trim()
        if ($name -match '^(.+):(\d+)$') { $name = $Matches[1]; $hold = [int]$Matches[2] }
        switch ($name.ToUpper()) {
            'UP' { Tap 0x26 $hold }
            'DOWN' { Tap 0x28 $hold }
            'LEFT' { Tap 0x25 $hold }
            'RIGHT' { Tap 0x27 $hold }
            'ENTER' { Tap 0x0D $hold }
            'ESC' { Tap 0x1B $hold }
            'SPACE' { Tap 0x20 $hold }
            'TAB' { Tap 0x09 $hold }
            'F1' { Tap 0x70 $hold }
            'BACKSPACE' { Tap 0x08 $hold }
            'SHIFT' { Tap 0x10 $hold }
            default {
                if ($name.Length -eq 1) {
                    $ch = [char]::ToUpperInvariant($name[0])
                    Tap ([byte][int]$ch) $hold
                }
            }
        }
    }
}
if ($X -ge 0 -and $Y -ge 0) {
    [FocusGame]::SetCursorPos($X, $Y) | Out-Null
    Start-Sleep -Milliseconds 250
}
if ($Click -and $X -ge 0 -and $Y -ge 0) {
    if ($Right) {
        [FocusGame]::mouse_event(8, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 80; [FocusGame]::mouse_event(16, 0, 0, 0, [IntPtr]::Zero)
    } else {
        [FocusGame]::mouse_event(2, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 80; [FocusGame]::mouse_event(4, 0, 0, 0, [IntPtr]::Zero)
    }
}
Start-Sleep -Seconds $Wait
Write-Host 'done'
