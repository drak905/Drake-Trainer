# helpers for live runs: dot-source this file
# Safety: keys and screenshots only happen when the game window is the foreground window.
Add-Type -AssemblyName System.Drawing, System.Windows.Forms
Add-Type @"
using System; using System.Runtime.InteropServices;
public class W32 {
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int cmd);
  [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr after, int x, int y, int cx, int cy, uint flags);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint flags, UIntPtr extra);
  [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint code, uint type);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int L, T, R, B; }
}
"@
[W32]::SetProcessDPIAware() | Out-Null
function Get-GWin { Get-Process 20XX -ErrorAction SilentlyContinue | Where-Object { $_.MainWindowHandle -ne 0 } | Select-Object -First 1 }
function Test-GFront { $p = Get-GWin; if (-not $p) { return $false }; $fp = 0; [W32]::GetWindowThreadProcessId([W32]::GetForegroundWindow(), [ref]$fp) | Out-Null; return ($fp -eq $p.Id) }
function Focus-G {
  $p = Get-GWin; if (-not $p) { return $false }
  [W32]::ShowWindow($p.MainWindowHandle, 9) | Out-Null
  [W32]::keybd_event(0x12, 0, 0, [UIntPtr]::Zero); [W32]::keybd_event(0x12, 0, 2, [UIntPtr]::Zero)   # ALT tap lifts the foreground lock
  [W32]::SetWindowPos($p.MainWindowHandle, [IntPtr](-1), 0, 0, 0, 0, 0x43) | Out-Null               # topmost, no move/size
  [W32]::SetForegroundWindow($p.MainWindowHandle) | Out-Null
  Start-Sleep -Milliseconds 500
  return (Test-GFront)
}
function Send-Key([byte]$vk, [int]$ms = 120) {
  if (-not (Test-GFront)) { Write-Host "ABORT: game window is not in front, key $vk not sent"; return $false }
  $sc = [byte][W32]::MapVirtualKey($vk, 0)
  $ext = if ($vk -ge 0x25 -and $vk -le 0x28) { 1 } else { 0 }
  [W32]::keybd_event($vk, $sc, $ext, [UIntPtr]::Zero); Start-Sleep -Milliseconds $ms
  [W32]::keybd_event($vk, $sc, ($ext -bor 2), [UIntPtr]::Zero); Start-Sleep -Milliseconds 250
  return $true
}
function Shot([string]$path) {
  if (-not (Focus-G)) { Write-Host "NOT SAVED: game window is not in front"; return }
  $p = Get-GWin
  $r = New-Object W32+RECT; [W32]::GetWindowRect($p.MainWindowHandle, [ref]$r) | Out-Null
  $w = $r.R - $r.L; $h = $r.B - $r.T
  $bmp = New-Object System.Drawing.Bitmap $w, $h
  $g = [System.Drawing.Graphics]::FromImage($bmp); $g.CopyFromScreen($r.L, $r.T, 0, 0, $bmp.Size)
  $bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png); $g.Dispose(); $bmp.Dispose()
  Write-Host "saved $path ($w x $h)"
}
# VK codes: Z=0x5A X=0x58 UP=0x26 DOWN=0x28 LEFT=0x25 RIGHT=0x27 ENTER=0x0D ESC=0x1B P=0x50
Add-Type @"
using System; using System.Runtime.InteropServices;
public class M32 { [DllImport("user32.dll")] public static extern bool SetCursorPos(int x,int y); [DllImport("user32.dll")] public static extern void mouse_event(uint f,uint dx,uint dy,uint d,UIntPtr e); }
"@
function Click-G([int]$x,[int]$y) {
  if (-not (Focus-G)) { Write-Host "ABORT click: game not in front"; return $false }
  $p = Get-GWin; $r = New-Object W32+RECT; [W32]::GetWindowRect($p.MainWindowHandle, [ref]$r) | Out-Null
  [M32]::SetCursorPos($r.L + $x, $r.T + $y) | Out-Null; Start-Sleep -Milliseconds 400
  [M32]::mouse_event(2,0,0,0,[UIntPtr]::Zero); Start-Sleep -Milliseconds 100; [M32]::mouse_event(4,0,0,0,[UIntPtr]::Zero); Start-Sleep -Milliseconds 600
  return $true
}



