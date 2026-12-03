"""Write the data\*.bin files with Vietnamese in the Italian columns.
usage: make_data.py OUTDIR [pseudo|json TRANSLATIONS.json]
translations json: {english text: vietnamese text}"""
import sys, os, json, re
sys.path.insert(0, os.path.dirname(__file__))
from datalib import *

PSEUDO = str.maketrans({'a': 'ạ', 'e': 'ế', 'i': 'ị', 'o': 'ờ', 'u': 'ữ', 'y': 'ỷ', 'd': 'đ', 'A': 'Ấ', 'E': 'Ể', 'O': 'Ơ', 'U': 'Ư', 'I': 'Ĩ', 'D': 'Đ'})
PICKER = 'Tiếng Việt'


def pseudo(t):
    return t.translate(PSEUDO)


def build(tr_fn, strict=True):
    out = {}
    missing = []
    for n in FILES:
        if n in ('e', 'i'):
            continue
        b = read(n)
        rows, eol, trail = parse(b)
        hdr = 0 if n == 'tip' else 1
        if n == 'opt':
            assert rows[0][6] == 'Italiano'
            rows[0][6] = PICKER
        for r in rows[hdr:]:
            if n == 'ph' and len(r) != 11:
                # odd row (helpnocash2, 20 columns): keep as is
                continue
            for ce, ci in zip(EN_COLS[n], IT_COLS[n]):
                en = r[ce]
                if n == 'c' and ce == 3 and en == '~':
                    r[ci] = r[IT_COLS['c'][1]]
                    continue
                v = tr_fn(en)
                if v is None:
                    missing.append((n, r[0], en[:50]))
                    continue
                r[ci] = v
        out[n] = unparse(rows, eol, trail)
    return out, missing


if __name__ == '__main__':
    outdir = sys.argv[1]
    mode = sys.argv[2]
    if mode == 'pseudo':
        fn = pseudo
    else:
        m = json.load(open(sys.argv[3], encoding='utf-8'))
        fn = lambda t: m.get(t)
    out, missing = build(fn)
    if missing:
        print('MISSING', len(missing), missing[:10])
    os.makedirs(outdir, exist_ok=True)
    for n, b in out.items():
        open(os.path.join(outdir, n + '.bin'), 'wb').write(b)
    print('wrote', len(out), 'files to', outdir)
