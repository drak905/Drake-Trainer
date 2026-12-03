import glob, os, struct
from PIL import Image
from fontlib import parse_font
G = r'E:\EpicGames\TwentyXX\fonts'
for p in sorted(glob.glob(G + r'\*_default.font'), key=lambda s: (int(os.path.basename(s).split('_')[2]), s)):
    f = parse_font(p)
    im = Image.open(p[:-5] + '_p0.png')
    gs = f['glyphs']
    maxy = max(g[2] + g[4] for g in gs)
    t = f['tail']
    nl = struct.unpack_from('<H', t, 8)[0]
    print(os.path.basename(p)[14:-13], 'size', f['size'], 'lh', f['lh'], 'base', f['base'], 'n', len(gs), 'png', im.size, im.mode, 'usedY', maxy, 'tailhead', t[:8].hex(), 'name', t[10:10 + nl].decode() == os.path.basename(p)[:-5].join(['fonts/', '_p0']), 'extra', len(t) - 10 - nl)
