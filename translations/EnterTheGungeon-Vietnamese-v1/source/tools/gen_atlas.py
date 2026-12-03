"""Render an OFL TTF into a white-on-transparent bitmap atlas (BMFont-like metrics, JSON).
usage: python gen_atlas.py <ttf> <em> <outprefix> [charsfile]
Metrics: size=em, lineHeight, base (baseline from line top), glyph list id,x,y,w,h,xo,yo,xadv (BMFont meaning)."""
import sys, json, math
from PIL import Image, ImageDraw, ImageFont
ttf, em, outp = sys.argv[1], int(sys.argv[2]), sys.argv[3]
chars_file = sys.argv[4] if len(sys.argv) > 4 and sys.argv[4] != '-' else None
LINE_OVR = int(sys.argv[5]) if len(sys.argv) > 5 else None
BASE_OVR = int(sys.argv[6]) if len(sys.argv) > 6 else None
VI = 'àáảãạăằắẳẵặâầấẩẫậèéẻẽẹêềếểễệìíỉĩịòóỏõọôồốổỗộơờớởỡợùúủũụưừứửữựỳýỷỹỵđÀÁẢÃẠĂẰẮẲẴẶÂẦẤẨẪẬÈÉẺẼẸÊỀẾỂỄỆÌÍỈĨỊÒÓỎÕỌÔỒỐỔỖỘƠỜỚỞỠỢÙÚỦŨỤƯỪỨỬỮỰỲÝỶỸỴĐ'
chars = set(chr(c) for c in range(32, 127)) | set(chr(c) for c in range(0xA0, 0x100)) | set(VI)
chars |= set('\u2018\u2019\u201c\u201d\u2026\u2013\u2014\u2022\u00b7\u00d7\u2192\u2190\u2191\u2193\u2665\u2605\u266a')
if chars_file:
    chars |= set(open(chars_file, encoding='utf-8').read())
chars = sorted(c for c in chars if c not in '\r\n\t')
font = ImageFont.truetype(ttf, em)
asc, desc = font.getmetrics()
line_h = asc + desc
base = asc
if LINE_OVR: line_h = LINE_OVR
if BASE_OVR: base = BASE_OVR
cell = []
for ch in chars:
    try:
        l, t, r, b = font.getbbox(ch, anchor='ls')   # relative to baseline origin
    except Exception:
        continue
    if font.getmask(ch).getbbox() is None and ch != ' ':
        continue
    adv = int(round(font.getlength(ch)))
    cell.append((ch, l, t, r, b, adv))
# pack: simple shelf
W = 512
x = y = 1; rowh = 0
glyphs = []
placed = []
for ch, l, t, r, b, adv in cell:
    w = max(0, r - l); h = max(0, b - t)
    if x + w + 1 > W: x = 1; y += rowh + 1; rowh = 0
    placed.append((ch, x, y, w, h, l, t, adv))
    x += w + 1; rowh = max(rowh, h)
H = 1
while H < y + rowh + 1: H *= 2
img = Image.new('RGBA', (W, H), (255, 255, 255, 0))
for ch, gx, gy, w, h, l, t, adv in placed:
    if w > 0 and h > 0:
        m = Image.new('L', (w + 2, h + 2), 0)
        d = ImageDraw.Draw(m)
        d.text((-l, -t), ch, font=font, fill=255, anchor='ls')
        m = m.crop((0, 0, w, h))
        glyph = Image.new('RGBA', (w, h), (255, 255, 255, 0))
        glyph.putalpha(m)
        img.paste(glyph, (gx, gy))
    glyphs.append({'id': ord(ch), 'x': gx, 'y': gy, 'w': w, 'h': h, 'xo': l, 'yo': base + t, 'xadv': adv})
img.save(outp + '.png')
json.dump({'size': em, 'lineHeight': line_h, 'base': base, 'scaleW': W, 'scaleH': H, 'glyphs': glyphs}, open(outp + '.json', 'w'))
import builtins
min_yo = min(g['yo'] for g in glyphs if g['h']); max_bot = max(g['yo'] + g['h'] for g in glyphs if g['h'])
print('glyph vertical extent: top', min_yo, 'bottom', max_bot, 'line', line_h)
print(outp, 'em', em, 'line', line_h, 'base', base, 'atlas', W, H, 'glyphs', len(glyphs))
