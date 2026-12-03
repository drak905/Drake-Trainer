import csv, json, re, sys
from PIL import ImageFont
BK = r'E:\002.Github\043.ReverseEngine\game-backup\wbdt\JosefinSans-Regular.ttf.VANILLA'
VF = r'E:\002.Github\043.ReverseEngine\artifacts\wbdt\run-B\bin_pc\font\DragonVietSans-Regular.ttf'
van = ImageFont.truetype(BK, 100)
vif = ImageFont.truetype(VF, 100)
tag = re.compile(r'<[^>]*>|%\([^)]*\)|\[/?[a-z]+\]')
def lines(s):
    s = s.replace('\\n', '\n')
    return s.split('\n')
def mw(font, s):
    return max(font.getlength(tag.sub('', x)) for x in lines(s))
main = {}
for r in csv.reader(open(r'E:\002.Github\043.ReverseEngine\artifacts\wbdt\run-B\bin_pc\strings\main.csv', encoding='utf8')):
    if len(r) > 9 and r[2]:
        main[r[2]] = r
ov = {}
for r in csv.reader(open(sys.argv[2] if len(sys.argv) > 2 else r'E:\002.Github\043.ReverseEngine\artifacts\wbdt\vi\tr\lang_04_sv.vi.csv', encoding='utf8')):
    if len(r) > 4 and r[2]:
        ov[r[2]] = r[4]
thr = float(sys.argv[1]) if len(sys.argv) > 1 else 1.0
out = []
for k, v in ov.items():
    if k not in main or k.startswith('language_'):
        continue
    m = main[k]
    lat = [mw(van, m[i]) for i in (4, 5, 6, 7, 8, 9) if m[i]]
    if not lat:
        continue
    lm = max(lat)
    vm = mw(vif, v)
    if lm > 0:
        out.append((vm / lm, k, int(lm), int(vm), v[:50].replace('\n', '|').replace('\\n', '|')))
out.sort(reverse=True)
n = 0
for o in out:
    if o[0] >= thr:
        print('%.2f %s latmax=%d vi=%d %s' % o)
        n += 1
print('total', len(out), 'flagged', n)
