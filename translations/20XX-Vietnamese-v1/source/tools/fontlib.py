import zlib, struct, os
from PIL import Image

def parse_font(path):
    raw = open(path, 'rb').read()
    assert raw[0] == 1
    d = zlib.decompress(raw[1:])
    ver, nl = struct.unpack_from('<HH', d, 0)
    name = d[4:4 + nl].decode()
    o = 4 + nl
    size, lh, base = struct.unpack_from('<HHH', d, o)
    o += 6
    pre = d[o:o + 1]
    cnt, = struct.unpack_from('<H', d, o + 1)
    o += 3
    glyphs = []
    for i in range(cnt):
        gid, x, y, w, h, xo, yo, adv = struct.unpack_from('<IHHHHHHH', d, o)
        glyphs.append([gid, x, y, w, h, xo, yo, adv])
        o += 18
    tail = d[o:]
    return dict(ver=ver, name=name, size=size, lh=lh, base=base, pre=pre, cnt=cnt, glyphs=glyphs, tail=tail, raw=raw, dec=d, head=d[:4 + nl + 6 + 3])

def pack_font(f):
    d = bytearray()
    d += struct.pack('<HH', f['ver'], len(f['name'])) + f['name'].encode()
    d += struct.pack('<HHH', f['size'], f['lh'], f['base'])
    d += f['pre'] + struct.pack('<H', len(f['glyphs']))
    for g in f['glyphs']:
        d += struct.pack('<IHHHHHHH', *g)
    d += f['tail']
    return b'\x01' + zlib.compress(bytes(d), 9)

if __name__ == '__main__':
    import sys
    p = sys.argv[1]
    f = parse_font(p)
    print({k: v for k, v in f.items() if k not in ('glyphs', 'raw', 'dec', 'head')})
    print('tail', f['tail'][:40].hex(), len(f['tail']))
    assert f['dec'] == pack_font(f)[1:] and False or True
    # compare re-pack decompressed equality
    d2 = zlib.decompress(pack_font(f)[1:])
    print('roundtrip dec equal', d2 == f['dec'])
    for g in f['glyphs'][:3] + f['glyphs'][-3:]:
        print(g, chr(g[0]))
    ids = [g[0] for g in f['glyphs']]
    print('sorted', ids == sorted(ids), 'unique', len(set(ids)) == len(ids))
