import sys
from PIL import Image
from fontlib import parse_font
p = r'E:\EpicGames\TwentyXX\fonts\Prototype_20XX_%s_115_100_%s_default' % (sys.argv[1], sys.argv[2])
f = parse_font(p + '.font')
im = Image.open(p + '_p0.png')
print(im.size, im.mode, 'bbox', im.getbbox())
rows = {}
for g in f['glyphs']:
    rows.setdefault(g[2], []).append(g)
for y, gs in sorted(rows.items()):
    print('row y', y, 'n', len(gs), 'maxx', max(g[1] + g[3] for g in gs), 'maxh', max(g[4] for g in gs))
x0, x1 = int(sys.argv[3]), int(sys.argv[4])
c = im.crop((x0, 0, x1, 64)).convert('RGBA')
bg = Image.new('RGBA', c.size, (60, 0, 90, 255))
bg.alpha_composite(c) if im.mode == 'RGBA' else None
out = (bg if im.mode == 'RGBA' else c.convert('L')).resize(((x1 - x0) * 4, 64 * 4), Image.NEAREST)
out.save(sys.argv[5])
