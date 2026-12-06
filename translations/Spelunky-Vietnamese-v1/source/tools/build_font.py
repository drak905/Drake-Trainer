"""Build Vietnamese glyphs for Spelunky's 3 bitmap fonts.
Reads the vanilla .fnt + decoded sheets (E:\scratch\spelunky-wad), writes to <out>:
  <name>.fnt (extra char lines, new scaleH), <name>_0.dds (enlarged, old DXT1 blocks kept byte for byte).
Glyphs are composed from the game's own letters and marks (max of white-fill/grey-outline images);
marks the fonts lack (hook, breve, horn, dot below, stroke of d) are drawn at 4x and outlined like the font."""
import sys, os, struct, math
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as ndi
import etcpak
from fontlib import *

OUT = sys.argv[1] if len(sys.argv) > 1 else r'E:\002.Github\043.ReverseEngine\artifacts\spelunky\vi\build\font'
os.makedirs(OUT, exist_ok=True)
SS = 4
TONES = {'\u0300': 'grave', '\u0301': 'acute', '\u0309': 'hook', '\u0303': 'tilde', '\u0323': 'dot'}
BASES = ['a', '\u0103', '\u00e2', 'e', '\u00ea', 'i', 'o', '\u00f4', '\u01a1', 'u', '\u01b0', 'y']

import unicodedata
def spec(ch):
    d = unicodedata.normalize('NFD', ch)
    base = d[0]; tone = None; qual = None
    for c in d[1:]:
        if c in TONES: tone = TONES[c]
        elif c == '\u0302': qual = 'circ'
        elif c == '\u0306': qual = 'breve'
        elif c == '\u031b': qual = 'horn'
    return base, qual, tone

def fillmask(a): return a >= 200
def bbox(m):
    ys, xs = np.where(m)
    return xs.min(), xs.max(), ys.min(), ys.max()
def shift(a, dx, dy):
    o = np.zeros_like(a)
    H, W = a.shape
    xs0, xs1 = max(0, dx), min(W, W + dx)
    ys0, ys1 = max(0, dy), min(H, H + dy)
    if xs1 > xs0 and ys1 > ys0:
        o[ys0:ys1, xs0:xs1] = a[ys0 - dy:ys1 - dy, xs0 - dx:xs1 - dx]
    return o
def comp(*arrs): return np.maximum.reduce(arrs)

def render_shape(draw_fn, R, size=(CH, CW)):
    """draw_fn(draw, S) draws white shapes on a 4x canvas; returns gray image fill=255, outline=127."""
    im = Image.new('L', (size[1] * SS, size[0] * SS), 0)
    draw_fn(ImageDraw.Draw(im), SS)
    m = np.array(im) >= 128
    cov = np.array(im.resize((size[1], size[0]), Image.BOX)).astype(np.float32) / 255
    out = cov * 255
    if R > 0:
        yy, xx = np.ogrid[-R * SS:R * SS + 1, -R * SS:R * SS + 1]
        disc = (xx * xx + yy * yy) <= (R * SS) ** 2
        dm = ndi.binary_dilation(m, structure=disc)
        oc = np.array(Image.fromarray((dm * 255).astype(np.uint8)).resize((size[1], size[0]), Image.BOX)).astype(np.float32) / 255
        out = np.maximum(out, oc * 127)
    return np.clip(out, 0, 255).astype(np.uint8)

def stroke(draw, pts, r, S):
    # polyline with round caps, points in canvas px
    P = [(x * S, y * S) for x, y in pts]
    for (x0, y0), (x1, y1) in zip(P[:-1], P[1:]):
        n = max(2, int(math.hypot(x1 - x0, y1 - y0) / (S * 0.5)))
        for k in range(n + 1):
            x = x0 + (x1 - x0) * k / n; y = y0 + (y1 - y0) * k / n
            draw.ellipse([x - r * S, y - r * S, x + r * S, y + r * S], fill=255)

def bez(p0, p1, p2, n=12):
    return [((1 - t) ** 2 * p0[0] + 2 * (1 - t) * t * p1[0] + t * t * p2[0],
             (1 - t) ** 2 * p0[1] + 2 * (1 - t) * t * p1[1] + t * t * p2[1]) for t in [i / n for i in range(n + 1)]]

class Font:
    def __init__(self, name, R):
        self.name, self.R = name, R
        self.lines, self.chars = load_fnt(name)
        self.sh = load_sheet(name)
        self.cv = lambda ch: on_canvas(self.sh, self.chars[ord(ch)])
        self.info = {}
        self.prep()

    def top_row(self, ch): return PY + self.chars[ord(ch)]['yoffset']

    def prep(self):
        cv = self.cv
        self.body = {}
        for ch in 'aeouyAEIOUY':
            self.body[ch] = cv(ch)
        # stem width -> stroke radius
        i = cv('i'); F = fillmask(i)
        x0, x1, y0, y1 = bbox(F)
        rows = [r for r in range(y0, y1 + 1) if F[r].any()]
        # split dot / stem by empty fill rows
        gaps = [r for r in range(y0, y1) if not F[r].any()]
        gap_top = min(gaps); gap_bot = max(gaps)
        self.dot_rows = (y0, gap_top - 1)
        self.stem_rows = (gap_bot + 1, y1)
        st = F[(self.stem_rows[0] + self.stem_rows[1]) // 2]
        self.stem_w = int(st.sum())
        # dot (with outline): rows above midpoint of the gap
        mid = (gap_top + gap_bot) // 2
        dot = i.copy(); dot[mid + 1:] = 0
        stem = i.copy(); stem[:mid + 1] = 0
        if self.R > 0:  # stem top lost its outline: rebuild from fill
            Fs = fillmask(stem)
            yy, xx = np.ogrid[-self.R:self.R + 1, -self.R:self.R + 1]
            disc = (xx * xx + yy * yy) <= self.R ** 2
            ol = ndi.binary_dilation(Fs, structure=disc)
            stem2 = np.where(Fs, 255, np.where(ol, 127, 0)).astype(np.uint8)
            stem = np.maximum(np.where(stem > 0, stem, 0), stem2)
        self.body['i'] = stem
        self.dot = dot
        self.dot_center = ((bbox(fillmask(dot))[0] + bbox(fillmask(dot))[1]) / 2, (bbox(fillmask(dot))[2] + bbox(fillmask(dot))[3]) / 2)
        # extract marks
        self.marks = {}
        for case, (b, circ, grave, acute, tilde) in {'l': ('a', '\u00e2', '\u00e0', '\u00e1', '\u00e3'),
                                                      'u': ('A', '\u00c2', '\u00c0', '\u00c1', '\u00c3')}.items():
            base = self.body[b]
            cut = self.top_row(b)
            bF = fillmask(base); bx0, bx1, _, _ = bbox(bF); bcx = (bx0 + bx1) / 2
            for nm, ch in (('circ', circ), ('grave', grave), ('acute', acute), ('tilde', tilde)):
                a = cv(ch).copy(); a[cut:] = 0
                m = fillmask(a); x0, x1, y0, y1 = bbox(m)
                rel = (x0 + x1) / 2 - bcx
                if nm in ('circ', 'tilde'): rel_use = 0.0
                else: rel_use = rel
                self.marks[(case, nm)] = dict(img=a, cx=(x0 + x1) / 2, rel=rel_use, x0=x0, x1=x1, y0=y0, y1=y1)
        # lowercase i: acute/grave from i-grave/acute glyphs (centered on the stem)
        sF = fillmask(self.body['i']); sx0, sx1, _, _ = bbox(sF); scx = (sx0 + sx1) / 2
        icut = self.top_row('i') + (self.stem_rows[0] - self.top_row('i'))
        self.i_marks = {}
        for nm, ch in (('grave', '\u00ec'), ('acute', '\u00ed')):
            a = cv(ch).copy(); a[self.stem_rows[0] - 1:] = 0
            m = fillmask(a); x0, x1, y0, y1 = bbox(m)
            self.i_marks[nm] = dict(img=a, cx=(x0 + x1) / 2, rel=(x0 + x1) / 2 - scx, x0=x0, x1=x1, y0=y0, y1=y1)

    def body_of(self, base, case):
        ch = {'\u0103': 'a', '\u00e2': 'a', '\u00ea': 'e', '\u00f4': 'o', '\u01a1': 'o', '\u01b0': 'u'}.get(base, base)
        if case == 'u': ch = ch.upper()
        return self.body[ch]

    def hook_mark(self, case):
        ref = self.marks[(case, 'acute')]
        w = ref['x1'] - ref['x0'] + 1; h = ref['y1'] - ref['y0'] + 1
        R = self.R
        t = max(1.2, self.stem_w * 0.30)
        W = h * 0.85; H = h * 1.0
        yb = ref['y1']  # bottom row of fill slot
        cx = ref['cx']
        top = yb - H
        def d(draw, S):
            p = bez((cx - 0.40 * W, top + 0.25 * H), (cx - 0.1 * W, top - 0.15 * H), (cx + 0.35 * W, top + 0.22 * H), 10)
            p += bez((cx + 0.35 * W, top + 0.22 * H), (cx + 0.5 * W, top + 0.55 * H), (cx + 0.02 * W, top + 0.6 * H), 8)
            p += [(cx + 0.02 * W, top + 0.6 * H), (cx + 0.02 * W, top + 0.95 * H)]
            stroke(draw, p, t / 2 * 1.25, S)
        img = render_shape(d, R)
        m = fillmask(img); x0, x1, y0, y1 = bbox(m)
        return dict(img=img, cx=(x0 + x1) / 2, rel=0.0, x0=x0, x1=x1, y0=y0, y1=y1)

    def breve_mark(self, case):
        ref = self.marks[(case, 'circ')]
        W = (ref['x1'] - ref['x0'] + 1) * 0.95; H = (ref['y1'] - ref['y0'] + 1) * 0.85
        t = max(1.2, self.stem_w * 0.30)
        cx = ref['cx']; top = ref['y0'] + 1
        def d(draw, S):
            pts = []
            for k in range(0, 25):
                a = math.pi * k / 24
                pts.append((cx - W / 2 * math.cos(a), top + (H - t) * math.sin(a)))
            stroke(draw, pts, t / 2 * 1.25, S)
        img = render_shape(d, self.R)
        m = fillmask(img); x0, x1, y0, y1 = bbox(m)
        return dict(img=img, cx=(x0 + x1) / 2, rel=0.0, x0=x0, x1=x1, y0=y0, y1=y1)

    def horn(self, body):
        F = fillmask(body); x0, x1, y0, y1 = bbox(F)
        t = max(1.5, self.stem_w * 0.32)
        h = y1 - y0
        xr = x1 - 1; yt = y0
        def d(draw, S):
            p = bez((xr - 0.5 * t, yt + 0.28 * h), (xr + 0.9 * t, yt + 0.15 * h), (xr + 1.9 * t, yt - 0.28 * h), 10)
            stroke(draw, p, t / 2 * 1.2, S)
        return render_shape(d, self.R)

    def dstroke(self, body):
        F = fillmask(body); x0, x1, y0, y1 = bbox(F)
        # stem of d = right-most vertical run at the top rows
        ry = y0 + (y1 - y0) // 4
        row = np.where(F[ry])[0]
        sx1 = row.max()
        sx0 = sx1 - self.stem_w
        t = max(2.0, self.stem_w * 0.38)
        yb = y0 + (y1 - y0) * 0.30
        def d(draw, S):
            draw.rectangle([(sx0 - self.stem_w * 0.55) * S, (yb - t / 2) * S, (sx1 + self.stem_w * 0.35) * S, (yb + t / 2) * S], fill=255)
        return render_shape(d, self.R)

    def dot_below(self, body, cx_shift=0):
        F = fillmask(body); x0, x1, y0, y1 = bbox(F)
        dx = int(round((x0 + x1) / 2 - self.dot_center[0] + cx_shift))
        dy = int(round((y1 + 3) - bbox(fillmask(self.dot))[2]))  # dot fill top 3 px under the baseline fill
        return shift(self.dot, dx, dy)

    def make(self, ch):
        base, qual, tone = spec(ch)
        case = 'u' if ch != ch.lower() else 'l'
        b = unicodedata.normalize('NFD', ch.lower())[0] if False else base
        bl = base.lower()
        body = self.body_of(bl, case)
        parts = [body]
        F = fillmask(body); bx0, bx1, by0, by1 = bbox(F); bcx = (bx0 + bx1) / 2
        marks = self.marks
        is_i = (bl == 'i' and case == 'l')
        def put(m, up=0, dx=0.0):
            tx = bcx + m['rel'] + dx
            return shift(m['img'], int(round(tx - m['cx'])), -int(up))
        mh = lambda m: m['y1'] - m['y0'] + 1
        up = 0
        if bl == 'd' and False: pass
        if qual == 'circ':
            m = marks[(case, 'circ')]; parts.append(put(m)); circ = m
            if tone in ('grave', 'acute'):
                t = marks[(case, tone)]
                half = (circ['x1'] - circ['x0']) / 2
                sgn = -1 if tone == 'grave' else 1
                parts.append(shift(t['img'], int(round(bcx + sgn * half * 0.95 - t['cx'])), -int(mh(circ) * 0.45)))
            elif tone in ('hook', 'tilde'):
                t = self.hook_mark(case) if tone == 'hook' else marks[(case, 'tilde')]
                parts.append(put(t, up=mh(circ) + 1))
        elif qual == 'breve':
            m = self.breve_mark(case)
            ref = marks[(case, 'circ')]
            parts.append(put(m, up=0)); 
            if tone in ('grave', 'acute', 'hook', 'tilde'):
                t = {'hook': self.hook_mark(case)}.get(tone) or marks[(case, tone)]
                parts.append(put(t, up=mh(m) + 1))
        else:
            if qual == 'horn':
                parts.append(self.horn(body))
            if tone in ('grave', 'acute') and is_i:
                parts.append(put(self.i_marks[tone]))
            elif tone in ('grave', 'acute', 'tilde'):
                parts.append(put(marks[(case, tone)]))
            elif tone == 'hook':
                parts.append(put(self.hook_mark(case)))
        if tone == 'dot':
            parts.append(self.dot_below(body, -0.12 * (bx1 - bx0) if bl == 'y' else 0))
        if is_i and tone is None:
            pass
        img = comp(*parts)
        # advance
        adv_base = self.chars[ord(bl.upper() if case == 'u' else bl)]['xadvance'] if ord(bl.upper() if case == 'u' else bl) in self.chars else 20
        adv = adv_base + (3 if qual == 'horn' else 0)
        return img, adv

    def make_d(self, ch):
        case = 'u' if ch == '\u0110' else 'l'
        if case == 'u':
            g = self.chars[0xd0]
            return on_canvas(self.sh, g), g['xadvance']
        g = self.chars[ord('d')]
        body = on_canvas(self.sh, g)
        return comp(body, self.dstroke(body)), g['xadvance']

def vietnamese_letters():
    out = []
    for b in BASES:
        for tn in ['', '\u0300', '\u0301', '\u0309', '\u0303', '\u0323']:
            for up in (False, True):
                ch = unicodedata.normalize('NFC', (b.upper() if up else b) + tn)
                out.append(ch)
    out += ['\u0111', '\u0110']
    return [c for c in dict.fromkeys(out) if len(c) == 1]

def pack_and_write(F, glyphs, orig_name, newH):
    lines, chars = F.lines, F.chars
    sheet_h = chars and max(g['y'] + g['height'] for g in chars.values())
    Y0 = (sheet_h + 3) // 4 * 4 + 4
    W = 512
    # crop glyphs
    items = []
    for ch, (img, adv) in glyphs.items():
        m = img > 0
        x0, x1, y0, y1 = bbox(m)
        crop = img[y0:y1 + 1, x0:x1 + 1]
        items.append((ord(ch), crop, x0 - PX, y0 - PY, adv))
    # shelf pack, 2 px gap
    x, y, rowh = 2, Y0, 0
    placed = []
    for cid, crop, xo, yo, adv in sorted(items, key=lambda t: -t[1].shape[0]):
        h, w = crop.shape
        if x + w + 2 > W:
            x = 2; y += rowh + 2; rowh = 0
        placed.append((cid, crop, x, y, xo, yo, adv)); x += w + 2; rowh = max(rowh, h)
    used = y + rowh + 2
    H = newH
    assert used <= H, (used, H)
    big = np.zeros((H, W), np.uint8)
    for cid, crop, px, py, xo, yo, adv in placed:
        big[py:py + crop.shape[0], px:px + crop.shape[1]] = crop
    return placed, big, Y0, used

def write_dds(name, big, Y0, newH):
    src = open(rf'{WADX}\{name}_0.dds', 'rb').read()
    hdr = bytearray(src[:128]); body = src[128:]
    w = 512
    oldH = struct.unpack('<I', hdr[12:16])[0]
    # keep original blocks for rows < Y0, encode the rest
    keep = (Y0 // 4) * (w // 4) * 8
    rgba = np.dstack([big[Y0:], big[Y0:], big[Y0:], np.full_like(big[Y0:], 255)])
    enc = etcpak.compress_bc1(rgba.tobytes(), w, newH - Y0)
    hdr[12:16] = struct.pack('<I', newH)
    hdr[20:24] = struct.pack('<I', (w // 4) * (newH // 4) * 8)
    data = bytes(hdr) + body[:keep] + enc
    open(rf'{OUT}\{name}_0.dds', 'wb').write(data)
    return len(data)

def write_fnt(F, placed, newH, advs):
    lines = list(F.lines)
    out = []
    for l in lines:
        if l.startswith('common '):
            l = re.sub(r'scaleH=\d+', f'scaleH={newH}', l)
        out.append(l)
    # insert chars before first 'kernings'
    idx = next(i for i, l in enumerate(out) if l.startswith('kernings'))
    newc = []
    for cid, crop, px, py, xo, yo, adv in sorted(placed, key=lambda t: t[0]):
        newc.append(f'char id={cid:<5}x={px:<5} y={py:<5} width={crop.shape[1]:<5} height={crop.shape[0]:<5} xoffset={xo:<5} yoffset={yo:<5} xadvance={adv:<5} page=0  chnl=15 ')
    out[idx:idx] = newc
    n = sum(1 for l in out if l.startswith('char id'))
    out = [f'chars count={n}' + ('\r' if l.endswith('\r') else '') if l.startswith('chars count') else l for l in out]
    open(rf'{OUT}\{F.name}.fnt', 'wb').write('\r\n'.join(out).encode('latin-1'))
    return n

if __name__ == '__main__':
    only = sys.argv[2:] or ['fontmain', 'fonthud', 'fontkid']
    for name in only:
        R = 0 if name == 'fontkid' else 3
        F = Font(name, R)
        letters = vietnamese_letters()
        missing = [c for c in letters if ord(c) not in F.chars]
        print(name, 'letters', len(letters), 'missing', len(missing))
        glyphs = {}
        for ch in missing:
            glyphs[ch] = F.make_d(ch) if ch in '\u0111\u0110' else F.make(ch)
        newH = 1024 if name != 'fontkid' else 512
        placed, big, Y0, used = pack_and_write(F, glyphs, name, newH)
        n = write_dds(name, big, Y0, newH)
        cnt = write_fnt(F, placed, newH, None)
        print(' rows used up to', used, 'of', newH, 'dds bytes', n, 'chars now', cnt)
        # preview of the new region
        Image.fromarray(big[Y0 - 4:used + 2]).save(rf'{OUT}\{name}_new.png')
        # preview sheet of all vi letters text
        np.save(rf'{OUT}\{name}_glyphs.npy', np.array([0]))
