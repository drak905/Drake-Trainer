import re, numpy as np
from PIL import Image
for n in ['fontmain', 'fonthud', 'fontkid']:
    lines = open(rf'E:\GOGGalaxy\Spelunky\Data\Textures\{n}.fnt', 'rb').read().decode('latin-1').split('\n')
    print(n, repr(lines[0][:200]))
    print(repr(lines[1]), repr(lines[2]), repr(lines[3]))
    chars = {}
    for l in lines:
        if l.startswith('char id'):
            d = dict(re.findall(r'(\w+)=(-?\d+)', l))
            chars[int(d['id'])] = {k: int(v) for k, v in d.items()}
    print('nchars', len(chars), 'tail lines', [l[:40] for l in lines if not l.startswith('char ') and not l.startswith('kerning ')][:8])
    im = np.array(Image.open(rf'E:\scratch\spelunky-wad\{n}_rgba.png'))[..., :3]
    vals, cnt = np.unique(im[..., 0], return_counts=True)
    print('top gray values', sorted(zip(cnt, vals))[-6:])
    print('rgb equal?', bool((im[..., 0] == im[..., 1]).all() and (im[..., 1] == im[..., 2]).all()))
    for c in 'aAeiouyd\u00e0\u00e1\u00e2\u00e3\u00c0\u00c1\u00c2\u00c3\u00ec\u00ed\u0131\u00d0':
        g = chars.get(ord(c))
        print(repr(c), g and {k: g[k] for k in ('x', 'y', 'width', 'height', 'xoffset', 'yoffset', 'xadvance')})
    print('lineHeight/base', lines[1])
    print('maxY used', max(g['y'] + g['height'] for g in chars.values()))
    print('ids >= 256:', sorted(i for i in chars if i >= 256))
