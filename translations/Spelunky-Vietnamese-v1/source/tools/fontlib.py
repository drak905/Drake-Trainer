import re, numpy as np
from PIL import Image

TEX = r'E:\GOGGalaxy\Spelunky\Data\Textures'
WADX = r'E:\scratch\spelunky-wad'

def load_fnt(name):
    raw = open(rf'{TEX}\{name}.fnt', 'rb').read().decode('latin-1')
    lines = raw.split('\r\n')
    chars = {}
    for l in lines:
        if l.startswith('char id'):
            d = {k: int(v) for k, v in re.findall(r'(\w+)=(-?\d+)', l)}
            chars[d['id']] = d
    return lines, chars

def load_sheet(name):
    return np.array(Image.open(rf'{WADX}\{name}_rgba.png').convert('L'))

def glyph(sheet, g):
    return sheet[g['y']:g['y'] + g['height'], g['x']:g['x'] + g['width']]

# Line canvas: pen at x = PX, line top at y = PY
CW, CH, PX, PY = 120, 120, 40, 40

def on_canvas(sheet, g):
    c = np.zeros((CH, CW), np.uint8)
    a = glyph(sheet, g)
    x = PX + g['xoffset']; y = PY + g['yoffset']
    c[y:y + a.shape[0], x:x + a.shape[1]] = a
    return c
