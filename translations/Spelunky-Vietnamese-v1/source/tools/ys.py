import re
def ld(n):
    t = open(rf'E:\002.Github\043.ReverseEngine\artifacts\spelunky\vi\build\font\{n}.fnt', 'rb').read().decode('latin-1').split('\r\n'); ch = {}
    for l in t:
        if l.startswith('char id'):
            d = {k: int(v) for k, v in re.findall(r'(\w+)=(-?\d+)', l)}; ch[d['id']] = d
    return ch
m = ld('fontmain'); h = ld('fonthud')
for c in 'ểươợộằậặĐđẶỐƠƯẮẨũệ':
    i = ord(c); print(c, 'main y', m[i]['y'] if i in m else None, 'hud y', h[i]['y'] if i in h else None)
