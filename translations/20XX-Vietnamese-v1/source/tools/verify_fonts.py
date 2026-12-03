import sys, os, glob, struct
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(__file__))
from fontlib import parse_font
from genfont import vi_letters
new = sys.argv[1]
van = r'E:\EpicGames\TwentyXX\fonts'
need = {ord(c) for c in vi_letters()}
bad = 0; n = 0
for p in sorted(glob.glob(os.path.join(new, '*.font'))):
    n += 1
    f = parse_font(p); o = parse_font(os.path.join(van, os.path.basename(p)))
    im = np.array(Image.open(p[:-5] + '_p0.png')); oi = np.array(Image.open(os.path.join(van, os.path.basename(p))[:-5] + '_p0.png'))
    ids = [g[0] for g in f['glyphs']]
    errs = []
    if ids != sorted(set(ids)): errs.append('order')
    if not need <= set(ids): errs.append('missing letters')
    h = struct.unpack_from('<H', f['tail'], 4)[0]; w = struct.unpack_from('<H', f['tail'], 2)[0]
    if (h, w) != im.shape: errs.append('tail dims %s vs %s' % ((h, w), im.shape))
    od = {g[0]: g for g in o['glyphs']}
    for g in f['glyphs']:
        if g[0] in od and g[0] not in (0x102, 0x103) and od[g[0]] != g: errs.append('changed %x' % g[0])
    for cp in od:
        if cp not in set(ids): errs.append('lost %x' % cp)
    used = max(g[2] + g[4] for g in o['glyphs'])
    oglyphs_px = np.zeros(oi.shape, bool)
    for g in o['glyphs']:
        oglyphs_px[g[2]:g[2] + g[4], g[1]:g[1] + g[3]] = True
    if oi[used:].any(): errs.append('old image not blank below used area')
    if not np.array_equal(im[:used], oi[:used]): errs.append('old pixels changed')
    for g in f['glyphs']:
        gid, x, y, gw, gh, xo, yo, adv = g
        if x + gw > im.shape[1] or y + gh > im.shape[0]: errs.append('glyph outside png %x' % gid)
    if f['size'] != o['size'] or f['lh'] != o['lh'] or f['base'] != o['base']: errs.append('header')
    if f['tail'][:2] != o['tail'][:2] or f['tail'][6:] != o['tail'][6:]: errs.append('tail other')
    if errs:
        bad += 1; print(os.path.basename(p), errs[:6])
print('fonts', n, 'bad', bad)
