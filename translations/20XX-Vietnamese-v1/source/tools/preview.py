import sys, numpy as np
from PIL import Image
sys.path.insert(0, r'E:\002.Github\043.ReverseEngine\twentyxx-vi\tools')
from fontlib import parse_font


def render(fontbase, text, scale=3):
    f = parse_font(fontbase + '.font')
    png = np.array(Image.open(fontbase + '_p0.png'))
    d = {g[0]: g for g in f['glyphs']}
    W = 40 + sum(d[ord(c)][7] if ord(c) in d else 8 for c in text) + 40
    H = f['lh'] * 3
    out = np.zeros((H, W), np.uint8)
    base = int(H * 0.62)
    x = 20
    for c in text:
        if ord(c) not in d:
            x += 8; continue
        gid, gx, gy, w, h, xo, yo, adv = d[ord(c)]
        xo = xo - 65536 if xo > 32767 else xo
        yo = yo - 65536 if yo > 32767 else yo
        top = base - yo; left = x + xo
        sub = out[top:top + h, left:left + w]
        np.maximum(sub, png[gy:gy + h, gx:gx + w][:sub.shape[0], :sub.shape[1]], out=sub)
        x += adv
    im = Image.fromarray(out, 'L')
    return im.resize((W * scale, H * scale), Image.NEAREST)


if __name__ == '__main__':
    base, outp = sys.argv[1], sys.argv[2]
    lines = sys.argv[3:]
    ims = [render(base, t, 3 if len(sys.argv) else 3) for t in lines]
    W = max(i.width for i in ims); H = sum(i.height for i in ims)
    o = Image.new('L', (W, H), 40); y = 0
    for i in ims:
        o.paste(i, (0, y)); y += i.height
    o.save(outp)
