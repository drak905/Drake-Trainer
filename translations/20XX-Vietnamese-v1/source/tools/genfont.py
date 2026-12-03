"""Add the missing Vietnamese letters to the 'default' bitmap font atlases.
Glyphs are composed from the game's own Prototype_20XX glyph bitmaps (base letters and
the marks that already exist in Latin-1 letters). Marks that Latin-1 lacks (hook above,
horn, stroke of d) come from mgenplus-1c-medium.ttf (Apache 2.0), scaled to the x-height.
Style s (1..3) = style-0 glyph grown by a round brush of radius s (checked against the
shipped glyphs)."""
import os, sys, glob, struct, unicodedata, zlib
import numpy as np
from PIL import Image, ImageFont, ImageDraw
sys.path.insert(0, os.path.dirname(__file__))
from fontlib import parse_font, pack_font

SRC = r'E:\EpicGames\TwentyXX'
MG = os.path.join(SRC, 'mgenplus-1c-medium.ttf')


def vi_letters():
    s = set()
    for ch in 'aăâeêioôơuưy':
        forms = [ch] + [unicodedata.normalize('NFC', ch + m) for m in ('\u0300', '\u0309', '\u0303', '\u0301', '\u0323')]
        for f in forms:
            s.add(f); s.add(f.upper())
    s.add('đ'); s.add('Đ')
    return sorted(c for c in s if ord(c) > 127)


class Atlas:
    def __init__(self, fontpath):
        self.path = fontpath
        self.f = parse_font(fontpath)
        self.png = np.array(Image.open(fontpath[:-5] + '_p0.png'))
        self.g = {x[0]: x for x in self.f['glyphs']}

    def bitmap(self, cp):
        gid, x, y, w, h, xo, yo, adv = self.g[cp]
        xo = xo - 65536 if xo > 32767 else xo
        return self.png[y:y + h, x:x + w].astype(np.float32), xo, -yo, adv  # left, top(y down from baseline)


class Layer:
    """sparse raster in pen coordinates (x right, y down from baseline)."""
    def __init__(self, arr=None, left=0, top=0):
        self.a = arr if arr is not None else np.zeros((0, 0), np.float32)
        self.l = left; self.t = top

    @property
    def empty(self):
        return self.a.size == 0 or self.a.max() <= 0

    def bbox(self):
        ys, xs = np.nonzero(self.a > 8)
        if len(xs) == 0:
            return None
        return self.l + xs.min(), self.t + ys.min(), self.l + xs.max() + 1, self.t + ys.max() + 1  # x0,y0,x1,y1

    def shifted(self, dx, dy):
        return Layer(self.a, self.l + int(round(dx)), self.t + int(round(dy)))


def merge(layers):
    layers = [L for L in layers if L is not None and L.a.size]
    x0 = min(L.l for L in layers); y0 = min(L.t for L in layers)
    x1 = max(L.l + L.a.shape[1] for L in layers); y1 = max(L.t + L.a.shape[0] for L in layers)
    out = np.zeros((y1 - y0, x1 - x0), np.float32)
    for L in layers:
        sub = out[L.t - y0:L.t - y0 + L.a.shape[0], L.l - x0:L.l - x0 + L.a.shape[1]]
        np.maximum(sub, L.a, out=sub)
    return Layer(out, x0, y0)


def diff(a, b):
    """a minus b (a has extra marks), result layer clipped at 0, faint residue removed."""
    m = merge([a, b])
    A = np.zeros_like(m.a); B = np.zeros_like(m.a)
    A[a.t - m.t:a.t - m.t + a.a.shape[0], a.l - m.l:a.l - m.l + a.a.shape[1]] = a.a
    B[b.t - m.t:b.t - m.t + b.a.shape[0], b.l - m.l:b.l - m.l + b.a.shape[1]] = b.a
    d = np.clip(A - B, 0, 255)
    d[d < 40] = 0
    return crop(Layer(d, m.l, m.t))


def crop(L):
    ys, xs = np.nonzero(L.a > 0)
    if len(xs) == 0:
        return Layer()
    return Layer(L.a[ys.min():ys.max() + 1, xs.min():xs.max() + 1].copy(), L.l + xs.min(), L.t + ys.min())


def disk(r):
    n = int(np.ceil(r))
    yy, xx = np.mgrid[-n:n + 1, -n:n + 1]
    return (xx * xx + yy * yy) <= r * r + 0.25


def dilate(L, r):
    if r <= 0 or L.empty:
        return L
    se = disk(r)
    n = se.shape[0] // 2
    p = np.pad(L.a, n)
    out = np.zeros_like(p)
    for dy in range(-n, n + 1):
        for dx in range(-n, n + 1):
            if se[dy + n, dx + n]:
                out = np.maximum(out, np.roll(np.roll(p, dy, 0), dx, 1))
    return Layer(out, L.l - n, L.t - n)


class Mg:
    """mgenplus render matched to Prototype x-height."""
    def __init__(self, xh):
        # find pixel size where 'x' height equals xh
        best = None
        for px in range(6, 200):
            font = ImageFont.truetype(MG, px)
            b = font.getbbox('x', anchor='ls')
            h = -b[1]
            if best is None or abs(h - xh) < abs(best[1] - xh):
                best = (px, h)
            if h > xh + 2:
                break
        self.px = best[0]
        self.font = ImageFont.truetype(MG, self.px)

    def layer(self, ch):
        b = self.font.getbbox(ch, anchor='ls')
        pad = 4
        W = b[2] - b[0] + 2 * pad; H = b[3] - b[1] + 2 * pad
        im = Image.new('L', (W, H), 0)
        ImageDraw.Draw(im).text((pad - b[0], pad - b[1]), ch, font=self.font, fill=255, anchor='ls')
        return crop(Layer(np.array(im).astype(np.float32), b[0] - pad, b[1] - pad))


TONE = {'\u0301': 'acute', '\u0300': 'grave', '\u0303': 'tilde', '\u0309': 'hook', '\u0323': 'dot'}
MOD = {'\u0302': 'circ', '\u0306': 'breve', '\u031b': 'horn'}


class Builder:
    def __init__(self, atlas):
        self.A = atlas
        self.xh = -self.layer('x').bbox()[1]
        self.size = atlas.f['size']
        self.mg = Mg(self.xh)
        self.gap = max(1, round(self.size * 0.07))
        self._marks = {}

    def layer(self, ch):
        a, l, t, adv = self.A.bitmap(ord(ch))
        return crop(Layer(a, l, t))

    def adv(self, ch):
        return self.A.g[ord(ch)][7]

    def mark(self, kind, upper):
        key = (kind, upper)
        if key in self._marks:
            return self._marks[key]
        b = 'A' if upper else 'a'
        if kind in ('acute', 'grave', 'tilde'):
            acc = {'acute': 'Á á', 'grave': 'À à', 'tilde': 'Ã ã'}[kind].split()[0 if upper else 1]
            m = diff(self.layer(acc), self.layer(b))
        elif kind == 'circ':
            m = diff(self.layer('Â' if upper else 'â'), self.layer(b))
        elif kind in ('hook', 'breve'):
            mgb = self.mg.layer(b)
            comp = {'hook': ('Ả', 'ả'), 'breve': ('Ă', 'ă')}[kind][0 if upper else 1]
            m = diff(self.mg.layer(comp), mgb)
            # center the mark over the mg base, so it can be re-centered later
            bb = mgb.bbox(); mb = m.bbox()
            m = m.shifted(-((bb[0] + bb[2]) / 2 - (mb[0] + mb[2]) / 2) * 0, 0)
            m.ref = ((bb[0] + bb[2]) / 2)
        elif kind == 'dot':
            d = self.layer('.')
            bb = d.bbox()
            m = Layer(d.a, d.l, d.t + (bb[3] - bb[1]) + self.gap + 0)  # pushed below baseline
            m = m.shifted(0, 0)
        else:
            raise KeyError(kind)
        self._marks[key] = m
        return m

    def center_over(self, mark, base_layer, kind, upper, ref_base='a'):
        """shift mark horizontally so its centre sits over base ink centre (relative to where it was extracted)."""
        rb = self.layer('A' if upper else 'a')
        rbb = rb.bbox()
        bb = base_layer.bbox()
        mb = mark.bbox()
        if kind in ('hook', 'breve'):
            # mark was extracted over mg base: its offset from that base centre
            mgb = self.mg.layer('A' if upper else 'a').bbox()
            off = (mb[0] + mb[2]) / 2 - (mgb[0] + mgb[2]) / 2
            target = (bb[0] + bb[2]) / 2 + off
            return mark.shifted(target - (mb[0] + mb[2]) / 2, 0)
        if kind == 'dot':
            target = (bb[0] + bb[2]) / 2
            return mark.shifted(target - (mb[0] + mb[2]) / 2, 0)
        off = (mb[0] + mb[2]) / 2 - (rbb[0] + rbb[2]) / 2
        target = (bb[0] + bb[2]) / 2 + off
        return mark.shifted(target - (mb[0] + mb[2]) / 2, 0)

    def build(self, ch):
        nfd = unicodedata.normalize('NFD', ch)
        if ch in ('đ', 'Đ'):
            base, mods, tone = ('d' if ch == 'đ' else 'D'), [], None
            upper = ch == 'Đ'
        else:
            base = nfd[0]; mods = [c for c in nfd[1:] if c in MOD]; tones = [c for c in nfd[1:] if c in TONE]
            tone = TONE[tones[0]] if tones else None
            upper = base.isupper()
        cap = base.upper() if upper else base
        dotless = base in 'iI' and not (tone == 'dot')
        if base == 'i' and tone != 'dot':
            body = self.layer('\u0131')
        elif base == 'I':
            body = self.layer('I')
        else:
            body = self.layer(base)
        parts = [body]
        stack_top = None  # y of top of structural mark, for stacking
        bb = body.bbox()
        if ch in ('đ', 'Đ'):
            hy = self.layer('-')
            hb = hy.bbox()
            th = max(1, hb[3] - hb[1])
            bw, bh = bb[2] - bb[0], bb[3] - bb[1]
            ov = max(1, round(self.size * 0.08))
            if upper:
                x0, x1 = bb[0] - ov, bb[0] + round(bw * 0.62)
                yc = bb[1] + bh * 0.5
            else:
                x0, x1 = bb[0] + round(bw * 0.28), bb[2] + ov
                yc = bb[1] + bh * 0.36
            y0 = int(round(yc - th / 2))
            parts.append(Layer(np.full((th, x1 - x0), 255, np.float32), x0, y0))
        for m in (mods[:1]):
            k = MOD[m]
            if k == 'horn':
                mgb = self.mg.layer(base)
                mgc = self.mg.layer(unicodedata.normalize('NFC', base + m))
                horn = diff(mgc, mgb)
                mb = mgb.bbox()
                dx = bb[2] - mb[2]
                parts.append(horn.shifted(dx, 0))
            else:
                mk = self.center_over(self.mark(k, upper), body, k, upper)
                parts.append(mk)
                stack_top = mk.bbox()[1]
                struct_bb = mk.bbox()
        if tone:
            mk0 = self.mark(tone, upper)
            mk = self.center_over(mk0, body, tone, upper)
            if tone == 'dot':
                mk = mk.shifted(0, 0)
            elif stack_top is not None:
                mk = scaled(mk, 0.72)
                m1 = mk.bbox()
                c0 = struct_bb
                cw = c0[2] - c0[0]
                ch_ = c0[3] - c0[1]
                dy = (c0[1] + 0.35 * ch_) - m1[3]
                cx = (c0[0] + c0[2]) / 2
                dx = {'acute': 0.30, 'hook': 0.30, 'grave': -0.30, 'tilde': 0.0}[tone] * cw
                mk = mk.shifted(cx + dx - (m1[0] + m1[2]) / 2, dy)
            parts.append(mk)
        return merge(parts), self.adv(base)


def scaled(L, f):
    im = Image.fromarray(np.clip(L.a, 0, 255).astype(np.uint8), 'L')
    w, h = max(1, round(im.width * f)), max(1, round(im.height * f))
    im = im.resize((w, h), Image.LANCZOS)
    cx = L.l + L.a.shape[1] / 2; cy = L.t + L.a.shape[0] / 2
    return crop(Layer(np.array(im).astype(np.float32), int(round(cx - w / 2)), int(round(cy - h / 2))))


def style_layer(L, style):
    return dilate(L, style)


def next_pow2(n):
    p = 1
    while p < n:
        p *= 2
    return p


def process(fontpath, outdir, chars, preview=None):
    A = Atlas(fontpath)
    style = int(os.path.basename(fontpath).split('_')[5])
    B = Builder(A)
    new = {}
    for ch in chars:
        if ord(ch) in A.g and ch not in 'Ăă':
            continue
        L, adv = B.build(ch)
        new[ord(ch)] = (style_layer(L, style), adv, ch)
    # pack
    f = A.f
    pngh, pngw = A.png.shape
    used_y = max(g[2] + g[4] for g in f['glyphs'])
    pad = 2
    items = sorted(new.items())
    pos = {}
    x = 1; y = used_y + pad; rowh = 0
    for cp, (L, adv, ch) in items:
        h, w = L.a.shape
        if x + w + pad > pngw:
            x = 1; y += rowh + pad; rowh = 0
        pos[cp] = (x, y)
        x += w + pad; rowh = max(rowh, h)
    need = y + rowh + pad
    newh = pngh
    while newh < need:
        newh *= 2
    png = np.zeros((newh, pngw), np.uint8)
    png[:pngh] = A.png
    recs = [g for g in f['glyphs'] if g[0] not in new]
    for cp, (L, adv, ch) in items:
        x, y = pos[cp]
        h, w = L.a.shape
        png[y:y + h, x:x + w] = np.clip(L.a, 0, 255).astype(np.uint8)
        xo = L.l & 0xFFFF
        yo = (-L.t) & 0xFFFF
        recs.append([cp, x, y, w, h, xo, yo, adv])
    recs.sort(key=lambda g: g[0])
    f2 = dict(f); f2['glyphs'] = recs
    t = bytearray(f['tail'])
    struct.pack_into('<H', t, 4, newh)
    f2['tail'] = bytes(t)
    base = os.path.basename(fontpath)[:-5]
    os.makedirs(outdir, exist_ok=True)
    open(os.path.join(outdir, base + '.font'), 'wb').write(pack_font(f2))
    Image.fromarray(png, 'L').save(os.path.join(outdir, base + '_p0.png'), optimize=True)
    return len(new), newh, pngh


if __name__ == '__main__':
    out = sys.argv[1]
    sel = sys.argv[2:] or None
    chars = vi_letters()
    for p in sorted(glob.glob(os.path.join(SRC, 'fonts', '*_default.font'))):
        if sel and not any(s in p for s in sel):
            continue
        n, nh, oh = process(p, out, chars)
        print(os.path.basename(p), n, 'new glyphs', 'png height', oh, '->', nh, flush=True)
