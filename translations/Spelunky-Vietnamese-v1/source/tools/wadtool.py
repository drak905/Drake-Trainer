"""alltex.wad / alltex.wad.wix helper.
wix lines: 'name offset length' or '!group NAME' or blank. CRLF."""
import os, sys

def read_wix(path):
    raw = open(path, 'rb').read()
    lines = raw.decode('latin-1').split('\r\n')
    return lines

def entries(lines):
    out = []
    for i, l in enumerate(lines):
        p = l.split(' ')
        if l and not l.startswith('!') and len(p) == 3 and p[1].isdigit():
            out.append((i, p[0], int(p[1]), int(p[2])))
    return out

def extract(wad, wix, outdir):
    os.makedirs(outdir, exist_ok=True)
    lines = read_wix(wix)
    seen = set()
    f = open(wad, 'rb')
    for i, n, o, l in entries(lines):
        if (n, o) in seen: continue
        seen.add((n, o))
        f.seek(o)
        open(os.path.join(outdir, n), 'wb').write(f.read(l))
    return len(seen)

if __name__ == '__main__':
    gd = sys.argv[1]
    print(extract(os.path.join(gd, 'Data', 'Textures', 'alltex.wad'), os.path.join(gd, 'Data', 'Textures', 'alltex.wad.wix'), sys.argv[2]))
