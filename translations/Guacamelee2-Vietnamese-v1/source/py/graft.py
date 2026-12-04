"""Copy a few glyphs (tile + metrics) from one .fnt into another .fnt (same family and pixel size, other script).
Used so the language-list label "Tiếng Việt" renders when the UI language is Russian / Chinese / Korean."""
import numpy as np

import gfont


def graft(dst_data, src_data, chars):
    d = gfont.GFont(dst_data)
    s = gfont.GFont(src_data)
    have = {r['code'] for r in d.glyphs}
    srec = {r['code']: r for r in s.glyphs}
    stex = np.frombuffer(bytes(s.tex), np.uint8).reshape(s.th, s.tw)
    dtex = np.frombuffer(bytes(d.tex), np.uint8).reshape(d.th, d.tw)
    todo = [c for c in chars if ord(c) not in have and ord(c) in srec]
    if not todo:
        return dst_data, 0
    tiles = {}
    for c in todo:
        r = srec[ord(c)]
        u0, v0, u1, v1 = r['f4']
        c0, r0, c1, r1 = round(u0 * s.tw), round(v0 * s.th), round(u1 * s.tw), round(v1 * s.th)
        tiles[ord(c)] = (stex[r0:r1, c0:c1].copy(), r)
    gut = 2
    x, y, rowh = gut, d.th + gut, 0
    placed = {}
    for code, (t, r) in sorted(tiles.items()):
        h, w = t.shape
        if x + w + gut > d.tw:
            x, y, rowh = gut, y + rowh + gut, 0
        placed[code] = (x, y)
        x += w + gut
        rowh = max(rowh, h)
    new_th = y + rowh + gut
    tex = np.zeros((new_th, d.tw), np.uint8)
    tex[:d.th] = dtex
    recs = []
    for r in d.glyphs:
        u0, v0, u1, v1 = r['f4']
        r2 = dict(r)
        r2['f4'] = [u0, round(v0 * d.th) / new_th, u1, round(v1 * d.th) / new_th]
        recs.append(r2)
    for code, (px, py) in placed.items():
        t, r = tiles[code]
        h, w = t.shape
        tex[py:py + h, px:px + w] = t
        recs.append(dict(code=code, f4=[px / d.tw, py / new_th, (px + w) / d.tw, (py + h) / new_th],
                         a=list(r['a']), b=list(r['b']), tail=r['tail']))
    d.glyphs = recs
    d.th = new_th
    d.tex = bytearray(tex.tobytes())
    return d.build(), len(placed)
