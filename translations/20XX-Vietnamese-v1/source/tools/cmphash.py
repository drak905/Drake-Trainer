import sys
def load(p):
    d = {}
    for ln in open(p, encoding='utf-8-sig', errors='replace'):
        ln = ln.rstrip('\r\n')
        if not ln: continue
        h, _, n = ln.partition('  ')
        d[n.replace('/', '\\')] = h.upper()
    return d
a = load(sys.argv[1]); b = load(sys.argv[2])
common = [k for k in b if k in a]
bad = [k for k in common if a[k] != b[k]]
print('mine', len(b), 'other', len(a), 'compared', len(common), 'mismatch', len(bad), 'missing in other', len([k for k in b if k not in a]))
print(bad[:5])
