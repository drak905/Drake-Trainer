import re
B = r'E:\002.Github\043.ReverseEngine\artifacts\spelunky\vi\build\font'
def ld(n):
    ch = {}
    for l in open(rf'{B}\{n}.fnt', 'rb').read().decode('latin-1').split('\r\n'):
        if l.startswith('char id'):
            d = {k: int(v) for k, v in re.findall(r'(\w+)=(-?\d+)', l)}; ch[d['id']] = d
    return ch
m = ld('fontmain'); h = ld('fonthud')
bad = []
n = 0
for i in m:
    if i >= 0x100 and i in h and i not in (338, 339, 8211, 8212, 8216, 8217, 8218, 8220, 8221, 8222, 8224, 8225, 8226, 8230, 8240, 8249, 8250, 8482, 8364):
        n += 1
        if any(m[i][k] != h[i][k] for k in ('x', 'y', 'width', 'height', 'xoffset', 'yoffset', 'xadvance')): bad.append(i)
print('new glyphs compared', n, 'rect/metric mismatches', len(bad))
