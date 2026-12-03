import struct, sys, json, csv
import UnityPy
base = r'E:\EpicGames\NeonAbyss\NeonAbyss_Data'
env = UnityPy.load(base + r'\globalgamemanagers.assets')
raw = None
for o in env.objects:
    if o.type.name == 'MonoBehaviour':
        try:
            d = o.get_raw_data()
        except Exception:
            continue
        if b'UI/ACTIVATE' in d and len(d) > 100000:
            raw = d; print('found MonoBehaviour', o.path_id, len(d)); break
if raw is None:
    sys.exit('not found')
open(r'E:\002.Github\043.ReverseEngine\artifacts\neonabyss\vi\i2_raw.bin', 'wb').write(raw)

def rd_int(p): return struct.unpack_from('<i', raw, p)[0], p + 4
def rd_str(p):
    n, p = rd_int(p)
    if n < 0 or n > 200000 or p + n > len(raw): raise ValueError('bad str len %d at %d' % (n, p))
    s = raw[p:p + n].decode('utf-8')
    p += n
    p = (p + 3) & ~3
    return s, p

def parse_term(p):
    term, p = rd_str(p)
    ttype, p = rd_int(p)
    desc, p = rd_str(p)
    n, p = rd_int(p)
    if n < 0 or n > 64: raise ValueError('bad lang count %d' % n)
    langs = []
    for _ in range(n):
        s, p = rd_str(p); langs.append(s)
    touch = []
    n3, p = rd_int(p)
    if n3 < 0 or n3 > 64: raise ValueError('bad flags count %d' % n3)
    flags = list(raw[p:p + n3]); p += n3
    p = (p + 3) & ~3
    n2, p = rd_int(p)
    if n2 != 0: raise ValueError('touch count %d' % n2)
    return dict(term=term, type=ttype, desc=desc, langs=langs, touch=touch, flags=flags), p

first = raw.find(b'UI/ACTIVATE')
start = first - 4
print('first term string at', start)
terms = []
p = start
while True:
    try:
        t, np_ = parse_term(p)
    except Exception as e:
        print('stop at', p, 'after', len(terms), 'terms:', e)
        break
    terms.append(t); p = np_
print('terms parsed', len(terms), 'end offset', p, 'of', len(raw))
json.dump(terms, open(r'E:\002.Github\043.ReverseEngine\artifacts\neonabyss\vi\i2_terms.json', 'w', encoding='utf-8'), ensure_ascii=False)
print('after-term bytes:', raw[p:p + 64])


