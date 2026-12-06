#!/usr/bin/env python3
"""Build the Vietnamese font sheet for Space Grunts from the ORIGINAL uipcfont.png (256x32).

Original: three styles stacked at y=0 (white, 3x5 letters at cols 1-3 rows 1-5), y=8 (black, same) and
y=16 (white wide 5x5 at cols 0-4 rows 0-4); stride 6 px per letter; button icons below y=23.
Output sheet 512x128 = original (unchanged, top-left) + new area from y=32 with the 67 Vietnamese
capitals (accented capitals + D with stroke) for the 3 styles, built from the game's own glyphs plus
mark pixels.  Layout (must match GUI.java): band s at y = BAND_Y0 + s*BAND_H, glyph k at x = k*CELL_W,
CELL_W=7 wide, BAND_H=12 tall; source glyph row 0 sits at band row ZONE (=3), so marks up to 3 rows
above the letter fit.
"""
import sys, unicodedata, json
from PIL import Image

SRC = sys.argv[1] if len(sys.argv) > 1 else 'build/uipcfont_orig.png'
DST = sys.argv[2] if len(sys.argv) > 2 else 'build/uipcfont.png'

TONES = {'grave': '\u0300', 'acute': '\u0301', 'hook': '\u0309', 'tilde': '\u0303', 'dot': '\u0323'}
MODS = {'A': [None, '\u0306', '\u0302'], 'E': [None, '\u0302'], 'I': [None], 'O': [None, '\u0302', '\u031b'],
        'U': [None, '\u031b'], 'Y': [None]}
GLYPHS = []  # (char, base, mod, tone)
for b, mods in MODS.items():
    for m in mods:
        for tn in [None, 'grave', 'acute', 'hook', 'tilde', 'dot']:
            if m is None and tn is None:
                continue
            s = b + (m or '') + (TONES[tn] if tn else '')
            GLYPHS.append((unicodedata.normalize('NFC', s), b, m, tn))
GLYPHS.append(('\u0110', 'D', 'stroke', None))
assert len(GLYPHS) == 67, len(GLYPHS)
CHARS = ''.join(g[0] for g in GLYPHS)
assert len(set(CHARS)) == 67

CELL_W, BAND_H, ZONE = 7, 12, 3
BAND_Y0 = 32
W, H = 512, 128
STYLES = {  # fontID -> (source y, fill colour, band index)
    0: dict(y=0, fill=(255, 255, 255, 255), band=0),
    1: dict(y=8, fill=(0, 0, 0, 255), band=1),
    2: dict(y=16, fill=(255, 255, 255, 255), band=2),
}
BASE_IDX = {c: i for i, c in enumerate('ABCDEFGHIJKLMNOPQRSTUVWXYZ')}
STRIDE = 6
CENTRE = 2
# marks: (dx from cell col 0, row above the letter top: 1 = directly above, 2, 3)
M_ACUTE = [(3, 2), (2, 1)]
M_GRAVE = [(1, 2), (2, 1)]
M_HOOK = [(2, 2), (3, 2), (3, 1)]
M_TILDE = [(1, 1), (2, 2), (3, 1), (4, 2)]
M_CIRC = [(2, 2), (1, 1), (3, 1)]
M_BREVE = [(1, 2), (3, 2), (2, 1)]
TONE_M = {'acute': M_ACUTE, 'grave': M_GRAVE, 'hook': M_HOOK, 'tilde': M_TILDE}
# tone beside a circumflex / breve (to the right: cols 4-5)
TONE_SIDE = {'acute': [(5, 2), (4, 1)], 'grave': [(4, 2), (5, 1)], 'hook': [(4, 2), (5, 2), (5, 1)],
             'tilde': [(4, 1), (5, 2)]}


def build(src_path, dst_path):
    base = Image.open(src_path).convert('RGBA')
    assert base.size == (256, 32), base.size
    out = Image.new('RGBA', (W, H), (0, 0, 0, 0))
    out.paste(base, (0, 0))
    meta = {}
    for sid, st in STYLES.items():
        by = BAND_Y0 + st['band'] * BAND_H
        fill = st['fill']
        for k, (ch, b, m, tn) in enumerate(GLYPHS):
            cx = k * CELL_W
            bx = BASE_IDX[b] * STRIDE
            rows_used = []
            for yy in range(7):
                for xx in range(STRIDE):
                    p = base.getpixel((bx + xx, st['y'] + yy))
                    if p[3] > 0:
                        out.putpixel((cx + xx, by + ZONE + yy), p)
                        rows_used.append(yy)
            top, bottom = min(rows_used), max(rows_used)

            def put(dx, above):
                y = by + ZONE + top - above
                if 0 <= dx < CELL_W and 0 <= y - by < BAND_H:
                    out.putpixel((cx + dx, y), fill)

            def put_abs(dx, yrel):
                y = by + ZONE + yrel
                if 0 <= dx < CELL_W and 0 <= y - by < BAND_H:
                    out.putpixel((cx + dx, y), fill)

            if m == 'stroke':
                put_abs(0, (top + bottom) // 2)
            elif m in ('\u0302', '\u0306'):
                for dx, r in (M_CIRC if m == '\u0302' else M_BREVE):
                    put(dx, r)
                if tn in TONE_SIDE:
                    for dx, r in TONE_SIDE[tn]:
                        put(dx, r)
            else:
                if m == '\u031b':
                    if sid == 2:   # wide font: the next letter starts at col 6 with a bar, so the horn sits above-right
                        put_abs(4, top - 1)
                        put_abs(5, top - 1)
                    else:
                        put_abs(4, top)
                        put_abs(4, top + 1)
                if tn in TONE_M:
                    for dx, r in TONE_M[tn]:
                        put(dx, r)
            if tn == 'dot':
                put_abs(CENTRE, bottom + 1)
            if k == 0:
                meta[sid] = dict(top=top, bottom=bottom)
    out.save(dst_path)
    return meta


if __name__ == '__main__':
    meta = build(SRC, DST)
    print('chars', CHARS)
    print(json.dumps(meta))
