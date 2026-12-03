"""Check translated chunks.  usage: chunkcheck.py 01 [02 ...]   (reads work\\tr\\chunk_NN_en.json and chunk_NN_vi.json)
Prints every problem; exit 1 if any."""
import sys, os, json
sys.path.insert(0, os.path.dirname(__file__))
from parity import compare
from genfont import vi_letters

TR = r'E:\002.Github\043.ReverseEngine\twentyxx-vi\work\tr'
D = r'E:\EpicGames\TwentyXX\data'
base = open(os.path.join(D, 'charset_default.bnf'), 'rb').read().decode('utf-8')
ALLOWED = set(base) | set(vi_letters()) | set(chr(c) for c in range(32, 127))


def check(nn):
    en = json.load(open(os.path.join(TR, 'chunk_%s_en.json' % nn), encoding='utf-8'))
    p = os.path.join(TR, 'chunk_%s_vi.json' % nn)
    if not os.path.exists(p):
        print(nn, 'MISSING output file'); return 1
    vi = json.load(open(p, encoding='utf-8'))
    bad = 0
    for u in en:
        i = u['id']
        if i not in vi:
            print(nn, i, 'missing id'); bad += 1; continue
        v = vi[i]
        if not isinstance(v, str):
            print(nn, i, 'not a string'); bad += 1; continue
        pr = compare(u['en'], v)
        odd = sorted({c for c in v if c not in ALLOWED})
        if odd:
            pr.append(('glyph-missing', ''.join(odd)))
        if pr:
            bad += 1
            print(nn, i, pr, repr(u['en'][:60]), '=>', repr(v[:60]))
    extra = set(vi) - {u['id'] for u in en}
    if extra:
        print(nn, 'extra ids', sorted(extra)[:5]); bad += 1
    print(nn, 'units', len(en), 'problems', bad)
    return bad


if __name__ == '__main__':
    sys.exit(1 if sum(check(a) for a in sys.argv[1:]) else 0)
