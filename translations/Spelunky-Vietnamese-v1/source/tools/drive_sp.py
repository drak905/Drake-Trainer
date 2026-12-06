#!/usr/bin/env python3
"""Live-test driver for the Spelunky window (ctypes + dxcam). Talks only to a window of a process named Spelunky.exe
whose folder is the one in env SP_DIR (default E:\\scratch\\spelunky-vi).
  drive_sp.py shot <file.png>            capture the client area of the game window
  drive_sp.py shotz out.png x0 y0 x1 y1 scale
  drive_sp.py key <name> ...             press keys (enter, space, esc, up, down, left, right, tab, f1..f12, a-z)
  drive_sp.py seq name:wait_ms ...
  drive_sp.py hold <name> <ms>
  drive_sp.py rep <name> <count> <wait_ms>"""
import ctypes, sys, time, os
from ctypes import wintypes
user32 = ctypes.windll.user32
kernel32 = ctypes.windll.kernel32
user32.SetProcessDPIAware()
DIR = os.environ.get('SP_DIR', r'E:\scratch\spelunky-vi').lower().rstrip('\\')
VK = {'enter': 0x0D, 'space': 0x20, 'esc': 0x1B, 'up': 0x26, 'down': 0x28, 'left': 0x25, 'right': 0x27,
      'tab': 0x09, 'shift': 0x10, 'ctrl': 0x11}
for i in range(1, 13): VK['f%d' % i] = 0x6F + i
for c in 'abcdefghijklmnopqrstuvwxyz': VK[c] = ord(c.upper())
for c in '0123456789': VK[c] = ord(c)
EXT = {0x26, 0x28, 0x25, 0x27}

def proc_path(pid):
    h = kernel32.OpenProcess(0x1000, False, pid)
    if not h: return ''
    buf = ctypes.create_unicode_buffer(1024); n = wintypes.DWORD(1024)
    kernel32.QueryFullProcessImageNameW(h, 0, buf, ctypes.byref(n)); kernel32.CloseHandle(h)
    return buf.value

def find_window():
    found = []
    @ctypes.WINFUNCTYPE(wintypes.BOOL, wintypes.HWND, wintypes.LPARAM)
    def cb(hwnd, lp):
        if user32.IsWindowVisible(hwnd):
            pid = wintypes.DWORD(); user32.GetWindowThreadProcessId(hwnd, ctypes.byref(pid))
            p = proc_path(pid.value).lower()
            if p.endswith('\\spelunky.exe') and os.path.dirname(p) == DIR:
                r = wintypes.RECT(); user32.GetClientRect(hwnd, ctypes.byref(r))
                if r.right > 100: found.append(hwnd)
        return True
    user32.EnumWindows(cb, 0)
    return found[0] if found else None

def focus(h):
    user32.ShowWindow(h, 9); user32.SetForegroundWindow(h); time.sleep(0.25)

def rect(h):
    r = wintypes.RECT(); user32.GetClientRect(h, ctypes.byref(r))
    pt = wintypes.POINT(0, 0); user32.ClientToScreen(h, ctypes.byref(pt))
    return (pt.x, pt.y, pt.x + r.right, pt.y + r.bottom)

def keyev(vk, up):
    scan = user32.MapVirtualKeyW(vk, 0)
    flags = (2 if up else 0) | (1 if vk in EXT else 0)
    user32.keybd_event(vk, scan, flags, 0)

def press(name, ms=90):
    vk = VK[name.lower()]
    keyev(vk, False); time.sleep(ms / 1000.0); keyev(vk, True); time.sleep(0.12)

def shot(h, path):
    import dxcam
    from PIL import Image
    focus(h); time.sleep(0.3)
    x0, y0, x1, y1 = rect(h)
    cam = dxcam.create(output_color='RGB'); f = None
    for _ in range(10):
        f = cam.grab()
        if f is not None: break
        time.sleep(0.1)
    del cam
    img = Image.fromarray(f).crop((x0, y0, x1, y1)); img.save(path)
    print('saved', path, img.size)

def main():
    h = find_window()
    if not h: print('no Spelunky window in', DIR); sys.exit(2)
    cmd = sys.argv[1]
    if cmd == 'shot': shot(h, sys.argv[2])
    elif cmd == 'shotz':
        from PIL import Image
        shot(h, sys.argv[2])
        x0, y0, x1, y1, sc = [int(v) for v in sys.argv[3:8]]
        im = Image.open(sys.argv[2]).crop((x0, y0, x1, y1)); im = im.resize((im.width * sc, im.height * sc), Image.NEAREST)
        im.save(sys.argv[2].replace('.png', '_z.png'))
    elif cmd == 'key':
        focus(h)
        for k in sys.argv[2:]: press(k)
    elif cmd == 'hold': focus(h); press(sys.argv[2], int(sys.argv[3]))
    elif cmd == 'rep':
        focus(h)
        for _ in range(int(sys.argv[3])): press(sys.argv[2]); time.sleep(int(sys.argv[4]) / 1000.0)
    elif cmd == 'seq':
        focus(h)
        for item in sys.argv[2:]:
            k, _, w = item.partition(':'); press(k); time.sleep(int(w or 300) / 1000.0)
    else: print('unknown command')
main()
