"""Build all three fonts. Engine quirk (found in Spelunky.exe at 0x4e66db / 0x4e681e): for characters >= 0x100 the HUD font
(index 2) looks the glyph up in table 0 = fontmain.fnt (rect, offsets, advance) but draws it from the HUD texture. So the new
letters get IDENTICAL rects in fontmain and fonthud (union of both glyph boxes); the pictures differ. fontkid (index 1) uses its own table."""
import sys, os
sys.path.insert(0, os.path.dirname(__file__))
from build_font import *

def make_all(F, missing):
    return {ch: (F.make_d(ch) if ch in '\u0111\u0110' else F.make(ch)) for ch in missing}

def sheet_bottom(F):
    return (max(g['y'] + g['height'] for g in F.chars.values()) + 3) // 4 * 4 + 4

def shared_pack(Fm, Fh, gm, gh, newH):
    Y0 = max(sheet_bottom(Fm), sheet_bottom(Fh))
    items = []
    for ch in gm:
        a, advm = gm[ch]; b, advh = gh[ch]
        xa0, xa1, ya0, ya1 = bbox(a > 0); xb0, xb1, yb0, yb1 = bbox(b > 0)
        x0, x1, y0, y1 = min(xa0, xb0), max(xa1, xb1), min(ya0, yb0), max(ya1, yb1)
        items.append((ord(ch), a[y0:y1 + 1, x0:x1 + 1], b[y0:y1 + 1, x0:x1 + 1], x0 - PX, y0 - PY, advm))
    W = 512; x, y, rowh = 2, Y0, 0
    pm, ph = [], []
    for cid, ca, cb, xo, yo, adv in sorted(items, key=lambda t: -t[1].shape[0]):
        h, w = ca.shape
        if x + w + 2 > W:
            x = 2; y += rowh + 2; rowh = 0
        pm.append((cid, ca, x, y, xo, yo, adv)); ph.append((cid, cb, x, y, xo, yo, adv)); x += w + 2; rowh = max(rowh, h)
    used = y + rowh + 2
    assert used <= newH, used
    bigs = []
    for placed in (pm, ph):
        big = np.zeros((newH, W), np.uint8)
        for cid, crop, px, py, xo, yo, adv in placed:
            big[py:py + crop.shape[0], px:px + crop.shape[1]] = crop
        bigs.append(big)
    return pm, ph, bigs[0], bigs[1], Y0, used

letters = vietnamese_letters()
Fm = Font('fontmain', 3); Fh = Font('fonthud', 3); Fk = Font('fontkid', 0)
mm = [c for c in letters if ord(c) not in Fm.chars]; mh = [c for c in letters if ord(c) not in Fh.chars]
assert mm == mh, 'main and hud must miss the same letters'
print('missing', len(mm))
gm = make_all(Fm, mm); gh = make_all(Fh, mh)
pm, ph, bm, bh, Y0, used = shared_pack(Fm, Fh, gm, gh, 1024)
for F, placed, big, name in ((Fm, pm, bm, 'fontmain'), (Fh, ph, bh, 'fonthud')):
    n = write_dds(name, big, Y0, 1024); cnt = write_fnt(F, placed, 1024, None)
    print(name, 'rows used up to', used, 'dds bytes', n, 'chars', cnt)
    Image.fromarray(big[Y0 - 4:used + 2]).save(rf'{OUT}\{name}_new.png')
mk = [c for c in letters if ord(c) not in Fk.chars]
gk = make_all(Fk, mk)
placed, big, Y0k, usedk = pack_and_write(Fk, gk, 'fontkid', 512)
n = write_dds('fontkid', big, Y0k, 512); cnt = write_fnt(Fk, placed, 512, None)
print('fontkid rows used up to', usedk, 'dds bytes', n, 'chars', cnt)
Image.fromarray(big[Y0k - 4:usedk + 2]).save(rf'{OUT}\fontkid_new.png')
