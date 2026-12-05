#!/usr/bin/env python3
"""Build the Vietnamese font sheet for Meganoid from the ORIGINAL uipcfont.png.

Output sheet = original 512x256 (unchanged) + new area at y>=256 with the 67 Vietnamese
capitals (all accented capitals + D with stroke) for every text style, made from the base
glyphs plus small mark sprites.  Layout (must match GUI.java constants):
  band for style s starts at y = 256 + BAND_OF[s]*12 ; glyph k at x = k*7, 7 wide, 12 tall.
  Row 0 of a band is the cell row ROW0 (= mark zone start); base glyph row 0 sits at band row 3.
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

# styles: id -> (base y in sheet, fill colour, mark rows (relative to glyph top) , band index)
STYLES = {
    0: dict(y=0, fill=(255, 255, 255, 255), mrows=(-2, -1), band=0, outline=True),
    1: dict(y=8, fill=(0, 0, 0, 255), mrows=(-2, -1), band=1),
    2: dict(y=16, fill=(255, 255, 255, 255), mrows=(-3, -2), band=2),
    5: dict(y=40, fill=(199, 21, 21, 255), mrows=(-2, -1), band=3, outline=True),
    6: dict(y=48, fill=(249, 209, 40, 255), mrows=(-3, -2), band=4, outline=True),
}
CELL_W, CELL_H, BAND_H, ZONE = 7, 12, 12, 3   # base glyph row 0 sits at band row ZONE
BIG_Y0, BIG_PER_ROW = 256 + 5 * 12, 36        # style-7 area (2x glyphs), must match GUI.java
BASE_IDX = {c: i for i, c in enumerate('ABCDEFGHIJKLMNOPQRSTUVWXYZ')}
STRIDE = 6  # base sheet stride

# marks: list of (dx from glyph centre col 2, row 0=upper 1=lower)
M_ACUTE = [(1, 0), (0, 1)]
M_GRAVE = [(-1, 0), (0, 1)]
M_HOOK = [(0, 0), (1, 0), (1, 1)]
M_TILDE = [(-1, 1), (0, 0), (1, 1), (2, 0)]   # two diagonal strokes (wave), unlike the circumflex
M_CIRC = [(0, 0), (-1, 1), (1, 1)]
M_BREVE = [(-1, 0), (1, 0), (0, 1)]
TONE_M = {'acute': M_ACUTE, 'grave': M_GRAVE, 'hook': M_HOOK, 'tilde': M_TILDE}
# tone beside a circumflex/breve (right side, dx>=3)
TONE_SIDE = {'acute': [(4, 0), (3, 1)], 'grave': [(3, 0), (4, 1)], 'hook': [(3, 0), (4, 0), (4, 1)],
             'tilde': [(3, 1), (4, 0), (5, 0)]}
CENTRE = 2


def build(src_path, dst_path):
    base = Image.open(src_path).convert('RGBA')
    out = Image.new('RGBA', (512, 512), (0, 0, 0, 0))
    out.paste(base, (0, 0))
    meta = {}
    for sid, st in STYLES.items():
        by = 256 + st['band'] * BAND_H
        for k, (ch, b, m, tn) in enumerate(GLYPHS):
            cx = k * CELL_W
            src_letter = 'D' if b == 'D' else b
            bx = BASE_IDX[src_letter] * STRIDE
            # copy base glyph rows 0..6 (6 wide) into band row ZONE.. ; shift +1 col for stroke D
            shift = 1 if m == 'stroke' else 0
            rows_used = []
            for yy in range(7):
                for xx in range(STRIDE):
                    p = base.getpixel((bx + xx, st['y'] + yy))
                    if p[3] > 0 and cx + shift + xx < cx + CELL_W:
                        out.putpixel((cx + shift + xx, by + ZONE + yy), p)
                        rows_used.append(yy)
            top = min(rows_used)
            bottom = max(rows_used)
            fill = st['fill']

            def put(dx, row, col=fill):
                x = cx + shift + CENTRE + dx
                y = by + ZONE + top + st['mrows'][row]  # row 0/1 -> rows
                if 0 <= x - cx < CELL_W and 0 <= y - by < BAND_H:
                    out.putpixel((x, y), col)
            def put_abs(dx, yrel, col=fill):
                x = cx + shift + dx
                y = by + ZONE + yrel
                if 0 <= x - cx < CELL_W and 0 <= y - by < BAND_H:
                    out.putpixel((x, y), col)

            if m == 'stroke':
                mid = (top + bottom) // 2
                put_abs(0, mid)          # nub left of the stem
            elif m in ('\u0302', '\u0306'):
                for dx, r in (M_CIRC if m == '\u0302' else M_BREVE):
                    put(dx, r)
                if tn in TONE_SIDE:
                    for dx, r in TONE_SIDE[tn]:
                        put(dx, r)
            elif m == '\u031b':
                # horn: stub on the right of the letter, 2 rows from the top
                put_abs(4, top + 1)
                put_abs(4, top + 2)
                put_abs(4, top + 3)
                put_abs(5, top + 1)
                if tn in TONE_M:
                    for dx, r in TONE_M[tn]:
                        put(dx, r)
            else:
                if tn in TONE_M:
                    for dx, r in TONE_M[tn]:
                        put(dx, r)
            if tn == 'dot':
                x = cx + shift + CENTRE
                y = by + ZONE + bottom + 1
                out.putpixel((x, y), fill)
            if st.get('outline'):
                # black outline around the new mark pixels (above the glyph top and the dot below)
                new = []
                for yy in range(BAND_H):
                    for xx in range(CELL_W):
                        if out.getpixel((cx + xx, by + yy)) == fill and (yy < ZONE + top or yy > ZONE + bottom):
                            new.append((xx, yy))
                for xx, yy in new:
                    for ddx in (-1, 0, 1):
                        for ddy in (-1, 0, 1):
                            X, Y = xx + ddx, yy + ddy
                            if 0 <= X < CELL_W and 0 <= Y < BAND_H and out.getpixel((cx + X, by + Y))[3] == 0:
                                out.putpixel((cx + X, by + Y), (0, 0, 0, 255))
            if k == 0:
                meta[sid] = dict(top=top, bottom=bottom)
    # style 7 (big 2x font used on the game-over screen): the big glyphs are the small style-0 glyphs at 2x,
    # so the VI big glyphs are the style-0 VI cells scaled 2x (nearest).  36 per row, 14x24 each, from y=BIG_Y0.
    s0y = 256 + STYLES[0]['band'] * BAND_H
    for k in range(len(GLYPHS)):
        cell = out.crop((k * CELL_W, s0y, k * CELL_W + CELL_W, s0y + BAND_H)).resize((CELL_W * 2, BAND_H * 2), Image.NEAREST)
        out.paste(cell, ((k % BIG_PER_ROW) * CELL_W * 2, BIG_Y0 + (k // BIG_PER_ROW) * BAND_H * 2))
    out.save(dst_path)
    return meta


if __name__ == '__main__':
    meta = build(SRC, DST)
    print('chars', CHARS)
    print(json.dumps(meta))
